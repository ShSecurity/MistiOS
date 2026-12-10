/* The shell owns the VFS. Each entry stores a canonical absolute path. */
#define FILES 16
#define PATH_CAP 96
#define DATA_CAP 256
#define DISK_MAGIC 0x3153464du
enum { REGULAR = 1, DIRECTORY = 2 };
struct file {
    char name[PATH_CAP];
    char data[DATA_CAP];
    int used;
};
#define FS_SECTORS ((sizeof(struct file)*FILES+511)/512)
union volume {
    struct file entries[FILES];
    u8 bytes[FS_SECTORS*512];
    u16 words[FS_SECTORS*256];
};
static union volume volume, scratch, committed;
#define fs (volume.entries)
static char cwd[PATH_CAP]="/";
static u32 generation;
static int disk_enabled, active_bank=-1;
static union {
    u32 fields[128];
    u16 words[256];
} header;

static int ata_wait(u8 required) {
    for(u32 attempt=0;attempt<200000;attempt++) {
        u8 status=in(0x1f7);
        if(status==0||status==255)return 0;
        if(status&0x80)continue;
        if(status&0x21)return 0;
        if((status&required)==required)return 1;
    }
    return 0;
}
static int sector(u32 lba,u16 *data,int writing) {
    out(0x1f6,0xe0|((lba>>24)&15));
    for(int i=0;i<4;i++)in(0x3f6);
    if(!ata_wait(0))return 0;
    out(0x1f2,1);
    out(0x1f3,lba);
    out(0x1f4,lba>>8);
    out(0x1f5,lba>>16);
    out(0x1f7,writing?0x30:0x20);
    if(!ata_wait(8))return 0;
    if(writing) {
        for(int i=0;i<256;i++)__asm__ volatile("outw %0,%1"::"a"(data[i]),"Nd"((u16)0x1f0));
    } else {
        for(int i=0;i<256;i++)__asm__ volatile("inw %1,%0":"=a"(data[i]):"Nd"((u16)0x1f0));
    }
    for(int i=0;i<4;i++)in(0x3f6);
    return ata_wait(0);
}
static int flush_disk(void) {
    out(0x1f7,0xe7);
    for(int i=0;i<4;i++)in(0x3f6);
    return ata_wait(0);
}
static u32 checksum(const union volume *v) {
    u32 hash=2166136261u;
    for(u32 i=0;i<sizeof(v->bytes);i++)hash=(hash^v->bytes[i])*16777619u;
    return hash;
}
static int terminated_string(const char *s,u32 cap) {
    for(u32 i=0;i<cap;i++)if(!s[i])return 1;
    return 0;
}
static int load_bank(int bank) {
    u32 base=(u32)bank*(FS_SECTORS+1);
    if(!sector(base,header.words,0))return -1;
    if(header.fields[0]==0) {
        for(u32 i=1;i<128;i++)if(header.fields[i])return -1;
        return 0;
    }
    if(header.fields[0]!=DISK_MAGIC||header.fields[3]!=FS_SECTORS)return -1;
    for(u32 i=0;i<FS_SECTORS;i++) {
        if(!sector(base+i+1,scratch.words+i*256,0))return -1;
    }
    if(checksum(&scratch)!=header.fields[2])return -1;
    for(int i=0;i<FILES;i++) {
        const struct file *entry=&scratch.entries[i];
        if(entry->used&&(entry->used<REGULAR||entry->used>DIRECTORY||
            entry->name[0]!='/'||!entry->name[1]||
            !terminated_string(entry->name,PATH_CAP)||
            !terminated_string(entry->data,DATA_CAP)))return -1;
    }
    if(active_bank<0||(int)(header.fields[1]-generation)>0) {
        volume=scratch;
        generation=header.fields[1];
        active_bank=bank;
    }
    return 1;
}
/* Write the inactive bank and publish its header only after the data is flushed. */
static int save_volume(void) {
    if(!disk_enabled)return 1;
    int bank=active_bank==0?1:0;
    u32 base=(u32)bank*(FS_SECTORS+1);
    for(u32 i=0;i<FS_SECTORS;i++) {
        if(!sector(base+i+1,volume.words+i*256,1))goto failed;
    }
    if(!flush_disk())goto failed;
    zero(&header,sizeof(header));
    header.fields[0]=DISK_MAGIC;
    header.fields[1]=generation+1;
    header.fields[2]=checksum(&volume);
    header.fields[3]=FS_SECTORS;
    if(!sector(base,header.words,1)||!flush_disk())goto failed;
    active_bank=bank;
    generation++;
    committed=volume;
    return 1;
failed:
    volume=committed;
    line("Disk write failed");
    return 0;
}
static void mount_volume(void) {
    int first=load_bank(0),second=load_bank(1);
    disk_enabled=active_bank>=0||(first==0&&second==0);
    if(active_bank<0) {
        fs[0].used=REGULAR;
        copy(fs[0].name,"/welcome.txt",PATH_CAP);
        copy(fs[0].data,"Bienvenido a MistiOS",DATA_CAP);
    }
    committed=volume;
    line(disk_enabled?"VFS: persistent IDE disk":"VFS: RAM only");
}
static int prefix(const char *text,const char *start) {
    while(*start)if(*text++!=*start++)return 0;
    return 1;
}
static int below(const char *path,const char *dir) {
    if(eq(dir,"/"))return path[1]!=0;
    return prefix(path,dir)&&path[len(dir)]=='/';
}
static int filefind(const char *path) {
    for(int i=0;i<FILES;i++)if(fs[i].used&&eq(path,fs[i].name))return i;
    return -1;
}
static int is_directory(const char *path) {
    if(eq(path,"/"))return 1;
    int i=filefind(path);
    return i>=0&&fs[i].used==DIRECTORY;
}
static void parent_path(char *path) {
    u32 n=len(path);
    while(n>1&&path[n-1]!='/')n--;
    path[n>1?n-1:1]=0;
}
static int resolve(const char *arg,char *path) {
    if(!*arg)return 0;
    copy(path,*arg=='/'?"/":cwd,PATH_CAP);
    while(*arg) {
        while(*arg=='/')arg++;
        const char *start=arg;
        while(*arg&&*arg!='/')arg++;
        u32 count=(u32)(arg-start);
        if(!count||(count==1&&start[0]=='.'))continue;
        if(count==2&&start[0]=='.'&&start[1]=='.') {
            if(!is_directory(path))return 0;
            parent_path(path);
            continue;
        }
        u32 n=len(path);
        if(!is_directory(path))return 0;
        if(n+(n>1)+count>=PATH_CAP)return 0;
        if(n>1)path[n++]='/';
        for(u32 j=0;j<count;j++)path[n++]=start[j];
        path[n]=0;
    }
    return 1;
}
static int new_entry(const char *path,int type) {
    if(eq(path,"/")||filefind(path)>=0)return -1;
    for(int i=0;i<FILES;i++)if(!fs[i].used) {
        zero(&fs[i],sizeof(fs[i]));
        fs[i].used=type;
        copy(fs[i].name,path,PATH_CAP);
        return i;
    }
    return -1;
}
static const char *direct_child(const struct file *entry,const char *dir) {
    if(!entry->used||!below(entry->name,dir))return 0;
    const char *name=entry->name+len(dir)+(len(dir)>1);
    for(const char *p=name;*p;p++)if(*p=='/')return 0;
    return name;
}
static void tree_directory(const char *dir,u32 depth) {
    for(int i=0;i<FILES;i++) {
        const char *name=direct_child(&fs[i],dir);
        if(!name)continue;
        for(u32 level=0;level<depth;level++)say("  ");
        say(name);
        if(fs[i].used==DIRECTORY) {
            line("/");
            tree_directory(fs[i].name,depth+1);
        } else ch('\n');
    }
}
static void disk_usage(void) {
    u32 files=0,dirs=0,bytes=0;
    for(int i=0;i<FILES;i++) {
        if(fs[i].used==DIRECTORY)dirs++;
        else if(fs[i].used==REGULAR) {
            files++;
            bytes+=len(fs[i].data);
        }
    }
    line(disk_enabled?"Volume: persistent IDE disk":"Volume: RAM");
    say("Entries: ");
    num(files+dirs);
    say("/");
    num(FILES);
    say(" used, ");
    num(FILES-files-dirs);
    line(" free");
    say("Files: ");
    num(files);
    say("  Directories: ");
    num(dirs);
    say("  Text: ");
    num(bytes);
    line(" B");
}
static void list_directory(const char *path,int detailed) {
    int found=0;
    if(detailed) {
        say("Directory ");
        line(path);
        line("TYPE  NAME  SIZE");
    }
    for(int i=0;i<FILES;i++) {
        const char *name=direct_child(&fs[i],path);
        if(!name)continue;
        found=1;
        if(detailed)say(fs[i].used==DIRECTORY?"DIR   ":"FILE  ");
        say(name);
        if(fs[i].used==DIRECTORY)line("/");
        else {
            say("  ");
            num(len(fs[i].data));
            line(" B");
        }
    }
    if(!found)line("(empty directory)");
}
static int move_entry(const char *source,const char *target) {
    if(eq(target,"/")||filefind(target)>=0||below(target,source))return 0;
    if(eq(cwd,source)||below(cwd,source))return 0;
    u32 old_len=len(source),new_len=len(target);
    for(int i=0;i<FILES;i++)if(fs[i].used&&below(fs[i].name,source)) {
        if(new_len+len(fs[i].name)-old_len>=PATH_CAP)return 0;
    }
    for(int i=0;i<FILES;i++)if(fs[i].used&&(eq(fs[i].name,source)||below(fs[i].name,source))) {
        char updated[PATH_CAP];
        copy(updated,target,PATH_CAP);
        copy(updated+new_len,fs[i].name+old_len,PATH_CAP-new_len);
        copy(fs[i].name,updated,PATH_CAP);
    }
    return 1;
}
static int vfs_command(const char *c,const char *arg,char *rest) {
    char path[PATH_CAP];
    if(eq(c,"pwd")) {
        line(cwd);
        return 1;
    }
    if(eq(c,"df")) {
        if(*arg)line("Usage: df");
        else disk_usage();
        return 1;
    }
    int changing=eq(c,"cd"),listing=eq(c,"ls"),tree=eq(c,"tree");
    if(changing||listing||tree) {
        int detailed=listing&&eq(arg,"-l");
        const char *location=detailed?word(&rest):arg;
        if(*word(&rest))line(changing?"Usage: cd [DIR]":tree?"Usage: tree [DIR]":"Usage: ls [-l] [DIR]");
        else {
            if(!*location)location=changing?"/":cwd;
            if(!resolve(location,path)||!is_directory(path)) {
                say("Directory not found: ");
                line(location);
            } else if(changing)copy(cwd,path,PATH_CAP);
            else if(tree) {
                line(path);
                tree_directory(path,1);
            } else list_directory(path,detailed);
        }
        return 1;
    }
    int appending=eq(c,"append"),writing=appending||eq(c,"write");
    int touching=eq(c,"touch"),mkdir=eq(c,"mkdir");
    int cat=eq(c,"cat"),rm=eq(c,"rm"),rmdir=eq(c,"rmdir"),cp=eq(c,"cp"),mv=eq(c,"mv");
    if(!(writing||touching||mkdir||cat||rm||rmdir||cp||mv))return 0;
    int valid=resolve(arg,path);
    int i=valid?filefind(path):-1;
    if(writing||touching||mkdir) {
        u32 offset=appending&&i>=0&&fs[i].used==REGULAR?len(fs[i].data):0;
        if(writing&&offset+!!offset+len(rest)>=DATA_CAP)line("Too long");
        else {
            if(valid&&i<0)i=new_entry(path,mkdir?DIRECTORY:REGULAR);
            else if(mkdir)i=-1;
            if(i<0||(!mkdir&&fs[i].used!=REGULAR))line("Invalid name or VFS full");
            else {
                if(writing) {
                    if(offset)fs[i].data[offset++]='\n';
                    copy(fs[i].data+offset,rest,DATA_CAP-offset);
                }
                if(save_volume())line(appending?"Appended":writing?"Written":"Created");
            }
        }
    } else if(i<0||(!mv&&fs[i].used!=(rmdir?DIRECTORY:REGULAR))) {
        line(rmdir?"Directory not found":"File not found");
    } else if(cat)line(fs[i].data);
    else if(rm||rmdir) {
        if(rmdir) {
            if(eq(cwd,path)||below(cwd,path)) {
                line("Directory in use");
                return 1;
            }
            for(int j=0;j<FILES;j++)if(fs[j].used&&below(fs[j].name,path)) {
                line("Directory not empty");
                return 1;
            }
        }
        zero(&fs[i],sizeof(fs[i]));
        if(save_volume())line("Removed");
    } else {
        char target[PATH_CAP],*dest=word(&rest);
        if(!resolve(dest,target)||*word(&rest))line("Invalid destination");
        else if(mv) {
            if(!move_entry(path,target))line("Invalid destination or directory in use");
            else if(save_volume())line("Moved");
        } else {
            int j=new_entry(target,REGULAR);
            if(j<0)line("Invalid destination or VFS full");
            else {
                copy(fs[j].data,fs[i].data,DATA_CAP);
                if(save_volume())line("Copied");
            }
        }
    }
    return 1;
}
