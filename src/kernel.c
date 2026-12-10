/* MistiOS - educational i386 kernel, no hosted runtime. */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
#define N 16
#define PAGE 4096u
#define POOL 64
#define BASE 0x1000000u
static inline void out(u16 p,u8 v) {
    __asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));
}
static inline u8 in(u16 p) {
    u8 v;
    __asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));
    return v;
}
static inline u32 lock(void) {
    u32 f;
    __asm__ volatile("pushf; pop %0; cli":"=r"(f)::"memory");
    return f;
}
static inline void unlock(u32 f) {
    if(f&512)__asm__ volatile("sti":::"memory");
}
static inline void yield(void) {
    __asm__ volatile("int $0x30":::"memory");
}
static void zero(void *p,u32 n) {
    u8 *q=p;
    while(n--)*q++=0;
}
static u32 len(const char*s) {
    u32 n=0;
    while(s[n])n++;
    return n;
}
static int eq(const char*a,const char*b) {
    while(*a&&*a==*b) {
        a++;
        b++;
    }
    return *a==*b;
}
static void copy(char*d,const char*s,u32 cap) {
    if(!cap)return;
    while(--cap&&*s)*d++=*s++;
    *d=0;
}
static int number(const char*s) {
    int n=0;
    if(!*s)return -1;
    while(*s) {
        if(*s<'0'||*s>'9'||n>1000000)return -1;
        n=n*10+*s++-'0';
    }
    return n;
}
/* VGA text buffer and UART: output is serialized against timer preemption. */
static volatile u16 *const vga=(u16*)0xb8000;
static u32 pos;
static u8 color=0x0f;
static void serial_init(void) {
    out(0x3f9,0);
    out(0x3fb,0x80);
    out(0x3f8,1);
    out(0x3f9,0);
    out(0x3fb,3);
    out(0x3fa,0xc7);
    out(0x3fc,0x0b);
}
static void tx(char c) {
    while(!(in(0x3fd)&0x20));
    out(0x3f8,(u8)c);
}
static void cursor(void) {
    out(0x3d4,14);
    out(0x3d5,pos>>8);
    out(0x3d4,15);
    out(0x3d5,pos);
}
static void clear(void) {
    for(u32 i=0;i<2000;i++)vga[i]=(color<<8)|' ';
    pos=0;
    cursor();
}
static void ch(char c) {
    u32 f=lock();
    if(c=='\n') {
        tx('\r');
        tx('\n');
        pos=(pos/80+1)*80;
    }
    else if(c=='\b') {
        if(pos) {
            pos--;
            vga[pos]=(color<<8)|' ';
        }
        tx('\b');
        tx(' ');
        tx('\b');
    }
    else {
        tx(c);
        vga[pos++]=(color<<8)|(u8)c;
    }
    if(pos>=2000) {
        for(u32 i=0;i<1920;i++)vga[i]=vga[i+80];
        for(u32 i=1920;i<2000;i++)vga[i]=(color<<8)|' ';
        pos=1920;
    }
    cursor();
    unlock(f);
}
static void say(const char*s) {
    while(*s)ch(*s++);
}
static void line(const char*s) {
    say(s);
    ch('\n');
}
static void num(u32 v) {
    char b[11];
    int i=0;
    do {
        b[i++]='0'+v%10;
        v/=10;
    }
    while(v);
    while(i)ch(b[--i]);
}
static void hex(u32 v) {
    say("0x");
    for(int i=28;i>=0;i-=4)ch("0123456789ABCDEF"[(v>>i)&15]);
}
static const char keys[128]= {
    [2]='1',[3]='2',[4]='3',[5]='4',[6]='5',[7]='6',[8]='7',[9]='8',[10]='9',[11]='0',[12]='-',[13]='=',[14]='\b',[15]='\t',[16]='q',[17]='w',[18]='e',[19]='r',[20]='t',[21]='y',[22]='u',[23]='i',[24]='o',[25]='p',[26]='[',[27]=']',[28]='\n',[30]='a',[31]='s',[32]='d',[33]='f',[34]='g',[35]='h',[36]='j',[37]='k',[38]='l',[39]=';',[40]='\'',[41]='`',[43]='\\',[44]='z',[45]='x',[46]='c',[47]='v',[48]='b',[49]='n',[50]='m',[51]=',',[52]='.',[53]='/',[57]=' '
};
enum { KEY_UP=256, KEY_DOWN, KEY_LEFT, KEY_RIGHT, KEY_HOME, KEY_END, KEY_DELETE };
static int input(void) {
    static int shift,extended,escape,caps,caps_pressed;
    static const char shifted[128]={
        [2]='!',[3]='@',[4]='#',[5]='$',[6]='%',[7]='^',[8]='&',[9]='*',
        [10]='(',[11]=')',[12]='_',[13]='+',[26]='{',[27]='}',[39]=':',
        [40]='"',[41]='~',[43]='|',[51]='<',[52]='>',[53]='?'
    };
    if(in(0x3fd)&1) {
        int c=in(0x3f8);
        if(c==27) {
            escape=1;
            return 0;
        }
        if(escape==1) {
            escape=c=='['?2:0;
            return 0;
        }
        if(escape==2) {
            escape=c=='3'?3:0;
            if(c=='A')return KEY_UP;
            if(c=='B')return KEY_DOWN;
            if(c=='C')return KEY_RIGHT;
            if(c=='D')return KEY_LEFT;
            if(c=='H')return KEY_HOME;
            if(c=='F')return KEY_END;
            return 0;
        }
        if(escape==3) {
            escape=0;
            return c=='~'?KEY_DELETE:0;
        }
        return c=='\r'?'\n':c==127?'\b':c;
    }
    if(in(0x64)&1) {
        u8 s=in(0x60);
        if(s==0xe0) {
            extended=1;
            return 0;
        }
        if(extended) {
            extended=0;
            switch(s) {
                case 72:return KEY_UP;
                case 80:return KEY_DOWN;
                case 75:return KEY_LEFT;
                case 77:return KEY_RIGHT;
                case 71:return KEY_HOME;
                case 79:return KEY_END;
                case 83:return KEY_DELETE;
                default:return 0;
            }
        }
        if(s==42)shift|=1;
        else if(s==54)shift|=2;
        else if(s==170)shift&=~1;
        else if(s==182)shift&=~2;
        else if(s==58) {
            if(!caps_pressed)caps=!caps;
            caps_pressed=1;
        } else if(s==186)caps_pressed=0;
        else if(s<128) {
            char c=keys[s];
            if(c>='a'&&c<='z') {
                if((shift!=0)!=caps)c-=32;
            } else if(shift&&shifted[s])c=shifted[s];
            return c;
        }
    }
    return 0;
}
/* Interrupt descriptor table for protected mode. */
struct gate {
    u16 lo,sel;
    u8 zero,flags;
    u16 hi;
}
__attribute__((packed));
static struct gate idt[256];
extern void irq_timer(void),irq_yield(void),irq_fault(void);
static void gate(int n,void(*fn)(void)) {
    u32 a=(u32)fn;
    idt[n]=(struct gate) {
        a,8,0,0x8e,a>>16
    };
}
static void interrupts(void) {
    for(int i=0;i<256;i++)gate(i,irq_fault);
    gate(32,irq_timer);
    gate(48,irq_yield);
    struct {
        u16 size;
        u32 base;
    }
    __attribute__((packed)) p= {
        sizeof(idt)-1,(u32)idt
    };
    __asm__ volatile("lidt %0"::"m"(p));
    out(0x20,0x11);
    out(0xa0,0x11);
    out(0x21,32);
    out(0xa1,40);
    out(0x21,4);
    out(0xa1,2);
    out(0x21,1);
    out(0xa1,1);
    out(0x21,0xfe);
    out(0xa1,0xff);
    out(0x43,0x36);
    out(0x40,11932&255);
    out(0x40,11932>>8);
}
void fault(u32 *s) {
    (void)s;
    u32 a;
    __asm__ volatile("mov %%cr2,%0":"=r"(a));
    say("\nKERNEL EXCEPTION; CR2=");
    hex(a);
    line("; halted");
    for(;;)__asm__ volatile("cli; hlt");
}
/* Hardware paging: identity region plus a 64-frame allocation window. */
static u32 pd[1024] __attribute__((aligned(4096))), pt[4][1024] __attribute__((aligned(4096))), dynamic[1024] __attribute__((aligned(4096)));
static u8 used[POOL];
static void paging(void) {
    for(u32 i=0;i<4;i++) {
        pd[i]=(u32)pt[i]|3;
        for(u32 j=0;j<1024;j++)pt[i][j]=(i*0x400000+j*PAGE)|3;
    }
    pd[4]=(u32)dynamic|3;
    __asm__ volatile("mov %0,%%cr3"::"r"(pd):"memory");
    u32 cr;
    __asm__ volatile("mov %%cr0,%0":"=r"(cr));
    cr|=0x80010000u;
    __asm__ volatile("mov %0,%%cr0"::"r"(cr):"memory");
}
static void *alloc_page(void) {
    u32 f=lock();
    for(u32 i=0;i<POOL;i++)if(!used[i]) {
        used[i]=1;
        dynamic[i]=(0x800000+i*PAGE)|3;
        void *a=(void*)(BASE+i*PAGE);
        __asm__ volatile("invlpg (%0)"::"r"(a):"memory");
        zero(a,PAGE);
        unlock(f);
        return a;
    }
    unlock(f);
    return 0;
}
static int free_page(void *p) {
    u32 a=(u32)p;
    if(a<BASE||a>=BASE+POOL*PAGE||a%PAGE)return 0;
    u32 i=(a-BASE)/PAGE,f=lock();
    if(!used[i]) {
        unlock(f);
        return 0;
    }
    zero(p,PAGE);
    used[i]=0;
    dynamic[i]=0;
    __asm__ volatile("invlpg (%0)"::"r"(p):"memory");
    unlock(f);
    return 1;
}
/* PCB states and scheduler policies. */
enum {
    EMPTY,READY,RUN,BLOCK,SLEEP,DEAD,PAUSED
};
enum {
    RR,FCFS,SJF,PRIO
};
struct pcb {
    int id,group,state,prio;
    volatile int remaining;
    int kind,wait,held,phase;
    u32 *sp;
    void *page;
    u32 born,cpu,until,first,finished;
    char name[20];
};
static struct pcb tasks[N];
static u8 stacks[N][4096] __attribute__((aligned(16)));
static int current,policy=RR,nextid=1,last_worker,sticky_pid;
static volatile u32 ticks;
static u32 switches;
static int owner[2]= {
    -1,-1
},sem=1;
static u32 counter;
static struct  {
    int id,exit;
} audit[32];
static u32 auditpos;
static const char *states[]= {
    "EMPTY","READY","RUN","BLOCK","SLEEP","DEAD","PAUSED"
};
static const char *policies[]= {
    "RR","FCFS","SJF","PRIO"
};
static void record(int id,int exit) {
    u32 i=auditpos++%32;
    audit[i].id=id;
    audit[i].exit=exit;
}
static void release(int m) {
    owner[m]=-1;
    for(int i=1;i<N;i++)if(tasks[i].state==BLOCK&&tasks[i].wait==m) {
        tasks[i].state=READY;
        tasks[i].wait=-1;
    }
}
static void sem_release(void);
/* Release all owned resources before marking the PCB reusable. */
static void terminate(int i) {
    if(tasks[i].held) {
        tasks[i].held=0;
        sem_release();
    }
    for(int m=0;m<2;m++)if(owner[m]==i)release(m);
    void *page=tasks[i].page;
    int shared=0;
    for(int j=1;j<N;j++)if(j!=i&&tasks[j].state!=EMPTY&&tasks[j].state!=DEAD&&tasks[j].page==page)shared=1;
    if(page&&!shared)free_page(page);
    tasks[i].page=0;
    tasks[i].finished=ticks;
    tasks[i].state=DEAD;
    tasks[i].wait=-1;
    record(tasks[i].id,1);
}
static void sleep_ticks(u32 n) {
    u32 f=lock();
    tasks[current].until=ticks+n;
    tasks[current].state=SLEEP;
    yield();
    unlock(f);
}
static void mutex_take(int m) {
    u32 f=lock();
    while(owner[m]!=-1&&owner[m]!=current) {
        tasks[current].wait=m;
        tasks[current].state=BLOCK;
        yield();
    }
    owner[m]=current;
    tasks[current].wait=-1;
    unlock(f);
}
static void mutex_drop(int m) {
    u32 f=lock();
    if(owner[m]==current)release(m);
    unlock(f);
}
static void sem_take(void) {
    u32 f=lock();
    while(!sem) {
        tasks[current].wait=2;
        tasks[current].state=BLOCK;
        yield();
    }
    sem--;
    tasks[current].held=1;
    tasks[current].wait=-1;
    unlock(f);
}
static void sem_release(void) {
    u32 f=lock();
    sem++;
    for(int i=1;i<N;i++)if(tasks[i].state==BLOCK&&tasks[i].wait==2) {
        tasks[i].wait=-1;
        tasks[i].state=READY;
    }
    unlock(f);
}
static void sem_drop(void) {
    u32 f=lock();
    tasks[current].held=0;
    sem_release();
    unlock(f);
}
static void task_entry(void) {
    int me=current;
    struct pcb *p=&tasks[me];
    if(p->kind==1||p->kind==2) {
        int a=p->kind-1;
        mutex_take(a);
        sleep_ticks(20);
        mutex_take(1-a);
        mutex_drop(1-a);
        mutex_drop(a);
    }
    else if(p->kind==3) {
        for(int i=0;i<10;i++) {
            sem_take();
            u32 v=counter;
            sleep_ticks(1);
            counter=v+1;
            sem_drop();
            yield();
        }
    }
    else {
        while(p->remaining>0) {
            __asm__ volatile("pause");
        }
        u32 f=lock();
        (*(volatile u32*)p->page)++;
        unlock(f);
    }
    u32 f=lock();
    terminate(me);
    yield();
    unlock(f);
    for(;;)yield();
}
/* Fabricate the interrupt-return frame on a new private kernel stack. */
static int spawn(const char*name,int work,int prio,int group,int kind) {
    u32 f=lock();
    int i;
    for(i=1;i<N;i++)if(tasks[i].state==EMPTY||tasks[i].state==DEAD)break;
    if(i==N) {
        unlock(f);
        return -1;
    }
    void *page=0;
    if(group) {
        for(int j=1;j<N;j++)if(tasks[j].state!=EMPTY&&tasks[j].state!=DEAD&&tasks[j].group==group) {
            page=tasks[j].page;
            break;
        }
    }
    else {
        page=alloc_page();
        if(page)used[((u32)page-BASE)/PAGE]=2;
    }
    if(!page) {
        unlock(f);
        return -1;
    }
    struct pcb *p=&tasks[i];
    zero(p,sizeof(*p));
    p->page=page;
    p->id=nextid++;
    p->group=group?group:p->id;
    p->state=READY;
    p->prio=prio;
    p->remaining=work;
    p->kind=kind;
    p->wait=-1;
    p->born=ticks;
    copy(p->name,name,sizeof(p->name));
    u32 *s=(u32*)(stacks[i]+sizeof(stacks[i]));
    *--s=0x202;
    *--s=8;
    *--s=(u32)task_entry;
    for(int j=0;j<8;j++)*--s=0;
    p->sp=s;
    record(p->id,0);
    unlock(f);
    return p->id;
}
/* Interrupt stack: pusha, EIP, CS, EFLAGS. Returns a different saved stack. */
u32 *schedule(u32 *sp,int timer) {
    struct pcb *p=&tasks[current];
    p->sp=sp;
    if(timer) {
        ticks++;
        out(0x20,0x20);
        if(current&&p->state==RUN) {
            p->cpu++;
            if(p->kind==0&&p->remaining>0)p->remaining--;
        }
        for(int i=1;i<N;i++)if(tasks[i].state==SLEEP&&(int)(ticks-tasks[i].until)>=0)tasks[i].state=READY;
    }
    int old=current;
    if(p->state==RUN)p->state=READY;
    int chosen=-1;
    /* Shell gets a time slice every other tick, regardless of policy. */
    if(old!=0&&tasks[0].state==READY)chosen=0;
    else if(policy==RR) {
        for(int j=1;j<=N;j++) {
            int i=(last_worker+j)%N;
            if(i&&tasks[i].state==READY) {
                chosen=i;
                break;
            }
        }
    }
    else if((policy==FCFS||policy==SJF)&&last_worker&&tasks[last_worker].id==sticky_pid&&tasks[last_worker].state==READY)chosen=last_worker;
    else {
        for(int i=1;i<N;i++)if(tasks[i].state==READY) {
            if(chosen<0)chosen=i;
            else if((policy==FCFS&&tasks[i].id<tasks[chosen].id)||(policy==SJF&&tasks[i].remaining<tasks[chosen].remaining)||(policy==PRIO&&tasks[i].prio<tasks[chosen].prio))chosen=i;
        }
    }
    if(chosen<0)chosen=0;
    current=chosen;
    if(chosen){last_worker=chosen;sticky_pid=tasks[chosen].id;}
    tasks[chosen].state=RUN;
    if(chosen!=old)switches++;
    if(chosen&&!tasks[chosen].first)tasks[chosen].first=ticks+1;
    return tasks[chosen].sp;
}
static int slot(int id) {
    for(int i=1;i<N;i++)if(tasks[i].id==id&&tasks[i].state!=EMPTY&&tasks[i].state!=DEAD)return i;
    return -1;
}
/* Follow wait-for edges; a repeated node identifies a mutex cycle. */
static int cycle(void) {
    for(int i=1;i<N;i++) {
        int j=i;
        u32 seen=0;
        while(j>0&&tasks[j].state==BLOCK&&tasks[j].wait>=0&&tasks[j].wait<2) {
            if(seen&(1u<<j))return j;
            seen|=1u<<j;
            j=owner[tasks[j].wait];
        }
    }
    return -1;
}
static char *word(char **p) {
    while(**p==' ')(*p)++;
    char *s=*p;
    while(**p&&**p!=' ')(*p)++;
    if(**p)*(*p)++=0;
    return s;
}
#include "vfs.inc"

static void status(void) {
    say("ticks=");
    num(ticks);
    say(" switches=");
    num(switches);
    say(" policy=");
    line(policies[policy]);
}
static void ps(void) {
    u32 f=lock();
    line("PID  GROUP STATE  CPU LEFT PRIORITY NAME");
    for(int i=0;i<N;i++) {
        struct pcb *p=&tasks[i];
        if(p->state==EMPTY)continue;
        num(p->id);
        say("    ");
        num(p->group);
        say("    ");
        say(states[p->state]);
        say("    ");
        num(p->cpu);
        say("    ");
        num(p->remaining>0?p->remaining:0);
        say("    ");
        num(p->prio);
        say("    ");
        line(p->name);
    }
    unlock(f);
}
static void metrics(void) {
    u32 f=lock();
    line("PID RESPONSE TURNAROUND CPU (ticks)");
    for(int i=1;i<N;i++) {
        struct pcb*p=&tasks[i];
        if(p->state==EMPTY)continue;
        num(p->id);
        say("   ");
        if(p->first)num(p->first-1-p->born);
        else say("-");
        say("   ");
        if(p->state==DEAD)num(p->finished-p->born);
        else say("-");
        say("   ");
        num(p->cpu);
        ch('\n');
    }
    unlock(f);
}
static void mem(void) {
    u32 n=0;
    for(int i=0;i<POOL;i++)n+=!!used[i];
    say("Paging ON; frames ");
    num(n);
    say("/");
    num(POOL);
    line(" (4 KiB)");
}
static void selftest(void) {
    int pass=0;
    void*a=alloc_page(),*b=alloc_page();
    if(a&&b&&a!=b) {
        *(volatile u32*)a=0x12345678;
        *(volatile u32*)b=0xabcdef01;
        if(*(volatile u32*)a==0x12345678&&*(volatile u32*)b==0xabcdef01) {
            line("PASS paging read/write");
            pass++;
        }
    }
    if(a)free_page(a);
    if(b)free_page(b);
    int i=-1;
    for(int j=0;j<FILES;j++)if(!fs[j].used) {
        i=j;
        break;
    }
    if(i>=0) {
        fs[i].used=1;
        copy(fs[i].data,"MistiOS",256);
        if(eq(fs[i].data,"MistiOS")) {
            line("PASS VFS");
            pass++;
        }
        fs[i].used=0;
    }
    u32 t=ticks;
    while(ticks-t<2)__asm__ volatile("hlt");
    if(ticks>t) {
        line("PASS PIT IRQ");
        pass++;
    }
    say("SELFTEST ");
    num(pass);
    line("/3");
}
static void help(void) {
    line("SYSTEM: help about clear theme uptime top log selftest reboot metrics");
    line("CPU: ps spawn NAME TICKS PRIORITY | thread PID | kill PID");
    line("     sched rr|fcfs|sjf|prio | syncdemo | counter");
    line("     pause PID | resume PID | group PID | bench");
    line("MEM: mem alloc free SLOT pages");
    line("VFS: pwd | cd [DIR] | ls [-l] [DIR] | mkdir DIR | rmdir DIR");
    line("     touch PATH | write PATH TEXT | cat PATH | rm PATH");
    line("     cp SOURCE DEST | mv SOURCE DEST | tree [DIR] | df");
    line("     append PATH TEXT");
    line("EDIT: arrows, Home, End, Delete, Tab completes commands and paths");
    line("LOCKS: deadlock detect recover | status");
}
/* Shell commands execute in the guest kernel, not on the host. */
static void command(char *s) {
    char*c=word(&s),*a=word(&s);
    while(*s==' ')s++;
    if(!*c)return;
    if(eq(c,"help"))help();
    else if(eq(c,"about"))line("MistiOS 1.0.0 | Arequipa | i386 educational kernel");
    else if(eq(c,"clear"))clear();
    else if(eq(c,"theme")) {
        if(eq(a,"green"))color=0x0a;
        else if(eq(a,"amber"))color=0x0e;
        else color=0x0f;
        line("Theme updated");
    }
    else if(eq(c,"uptime")) {
        num(ticks/100);
        line(" seconds");
    }
    else if(eq(c,"status")||eq(c,"top")) {
        status();
        mem();
        ps();
    }
    else if(eq(c,"ps"))ps();
    else if(eq(c,"metrics"))metrics();
    else if(eq(c,"sched")) {
        if(eq(a,"rr"))policy=RR;
        else if(eq(a,"fcfs"))policy=FCFS;
        else if(eq(a,"sjf"))policy=SJF;
        else if(eq(a,"prio"))policy=PRIO;
        else {
            line("Use rr|fcfs|sjf|prio");
            return;
        }
        line(policies[policy]);
    }
    else if(eq(c,"spawn")) {
        int t=number(word(&s)),p=number(word(&s));
        if(!*a||t<1||t>10000||p<0||p>99) {
            line("Usage: spawn NAME TICKS PRIORITY");
            return;
        }
        int id=spawn(a,t,p,0,0);
        if(id<0)line("No PCB slots or frames");
        else {
            say("PID ");
            num(id);
            ch('\n');
        }
    }
    else if(eq(c,"thread")) {
        u32 f=lock();
        int i=slot(number(a));
        if(i<0)line("Process not found");
        else {
            int id=spawn("thread",100,5,tasks[i].group,0);
            if(id<0)line("No PCB slots or frames");
            else {
                say("TID ");
                num(id);
                ch('\n');
            }
        }
        unlock(f);
    }
    else if(eq(c,"pause")||eq(c,"resume")) {
        u32 f=lock();
        int i=slot(number(a));
        if(i>=0&&tasks[i].kind==0&&((eq(c,"pause")&&tasks[i].state==READY)||(eq(c,"resume")&&tasks[i].state==PAUSED))) {
            tasks[i].state=eq(c,"pause")?PAUSED:READY;
            line(states[tasks[i].state]);
        }
        else line("Invalid PID/state");
        unlock(f);
    }
    else if(eq(c,"group")) {
        u32 f=lock();
        int i=slot(number(a));
        if(i<0)line("PID not found");
        else {
            say("Group ");
            num(tasks[i].group);
            say(" page ");
            hex((u32)tasks[i].page);
            say(" completions ");
            num(*(u32*)tasks[i].page);
            ch('\n');
        }
        unlock(f);
    }
    else if(eq(c,"bench")) {
        u32 f=lock();
        int n=0,frames=0;
        for(int j=1;j<N;j++)if(tasks[j].state==EMPTY||tasks[j].state==DEAD)n++;
        for(int j=0;j<POOL;j++)if(!used[j])frames++;
        if(n<3||frames<3)line("Need 3 slots and frames");
        else {
            spawn("bench-long",90,8,0,0);
            spawn("bench-short",20,5,0,0);
            spawn("bench-mid",45,1,0,0);
            line("Benchmark started; use metrics after completion");
        }
        unlock(f);
    }
    else if(eq(c,"kill")) {
        u32 f=lock();
        int i=slot(number(a));
        if(i<0)line("PID not found");
        else {
            terminate(i);
            line("Killed");
        }
        unlock(f);
    }
    else if(eq(c,"syncdemo")) {
        u32 f=lock();
        int n=0;
        for(int i=1;i<N;i++) {
            if(tasks[i].state==EMPTY||tasks[i].state==DEAD)n++;
            else if(tasks[i].kind==3) {
                unlock(f);
                line("Sync already running");
                return;
            }
        }
        if(n<2) {
            unlock(f);
            line("Need 2 slots");
            return;
        }
        counter=0;
        int id=spawn("sync-A",0,5,0,3);
        if(id<0) {
            unlock(f);
            line("No frames");
            return;
        }
        spawn("sync-B",0,5,id,3);
        unlock(f);
        line("Two threads started; counter expected 20");
    }
    else if(eq(c,"counter")) {
        say("counter=");
        num(counter);
        ch('\n');
    }
    else if(eq(c,"deadlock")) {
        u32 f=lock();
        int n=0;
        for(int i=1;i<N;i++)if(tasks[i].state==EMPTY||tasks[i].state==DEAD)n++;
        int active=0;
        for(int i=1;i<N;i++)if(tasks[i].state!=EMPTY&&tasks[i].state!=DEAD&&(tasks[i].kind==1||tasks[i].kind==2))active=1;
        int frames=0;
        for(int j=0;j<POOL;j++)if(!used[j])frames++;
        if(n<2||frames<2||active||owner[0]!=-1||owner[1]!=-1)line("Busy; need 2 free slots and mutexes");
        else {
            spawn("lock-A",0,5,0,1);
            spawn("lock-B",0,5,0,2);
            line("Deadlock experiment started");
        }
        unlock(f);
    }
    else if(eq(c,"detect")||eq(c,"recover")) {
        u32 f=lock();
        int i=cycle();
        if(i<0)line("No deadlock");
        else {
            say("DEADLOCK PID ");
            num(tasks[i].id);
            ch('\n');
            if(eq(c,"recover")) {
                terminate(i);
                line("Victim terminated; mutex released");
            }
        }
        unlock(f);
    }
    else if(eq(c,"mem"))mem();
    else if(eq(c,"alloc")) {
        void*p=alloc_page();
        if(!p)line("Out of frames");
        else {
            say("slot=");
            num(((u32)p-BASE)/PAGE);
            say(" virtual=");
            hex((u32)p);
            ch('\n');
        }
    }
    else if(eq(c,"free")) {
        int i=number(a);
        if(i>=0&&i<POOL&&used[i]==1&&free_page((void*)(BASE+(u32)i*PAGE)))line("Freed");
        else line("Invalid slot");
    }
    else if(eq(c,"pages")) {
        for(int i=0;i<POOL;i++)if(used[i]) {
            num(i);
            say(" VA ");
            hex(BASE+i*PAGE);
            say(" PA ");
            hex(dynamic[i]&~4095u);
            say(used[i]==2?" GROUP":" SHELL");
            ch('\n');
        }
    }
    else if(eq(c,"log")) {
        u32 f=lock();
        u32 start=auditpos>32?auditpos-32:0;
        for(u32 i=start;i<auditpos;i++) {
            say(audit[i%32].exit?"EXIT PID ":"CREATE PID ");
            num(audit[i%32].id);
            ch('\n');
        }
        unlock(f);
    }
    else if(eq(c,"selftest"))selftest();
    else if(eq(c,"reboot")) {
        line("Rebooting");
        while(in(0x64)&2);
        out(0x64,0xfe);
    }
    else if(!vfs_command(c,a,s))line("Unknown command. Type help.");
}
#define LINE_CAP 384
#define HISTORY_CAP 8
static char history[HISTORY_CAP][LINE_CAP],draft[LINE_CAP];
static u32 history_count;
static const char *const commands[]={
    "help","about","clear","theme","uptime","top","status","log","selftest","reboot",
    "metrics","ps","spawn","thread","kill","sched","syncdemo","counter","pause",
    "resume","group","bench","mem","alloc","free","pages","pwd","cd","ls","mkdir",
    "rmdir","touch","write","append","cat","rm","cp","mv","tree","df",
    "deadlock","detect","recover","history"
};
static void cursor_left(void) {
    if(pos) {
        pos--;
        cursor();
        tx('\b');
    }
}
static void replace_line(char *buf,u32 *size,u32 *at,const char *replacement) {
    while(*at<*size)ch(buf[(*at)++]);
    while(*at) {
        ch('\b');
        (*at)--;
    }
    copy(buf,replacement,LINE_CAP);
    *size=len(buf);
    while(*at<*size)ch(buf[(*at)++]);
}
static const char *const path_commands[]={
    "ls","cd","mkdir","rmdir","touch","write","append","cat","rm","cp","mv","tree"
};
static int accepts_path(const char *buf,u32 start) {
    for(u32 i=0;i<sizeof(path_commands)/sizeof(path_commands[0]);i++) {
        const char *name=path_commands[i];
        u32 size=len(name);
        if(!prefix(buf,name)||buf[size]!=' ')continue;
        u32 args=0;
        for(u32 j=size;j<start;j++)if(buf[j]!=' '&&buf[j-1]==' ')args++;
        return args==0||((eq(name,"cp")||eq(name,"mv"))&&args==1);
    }
    return 0;
}
static void complete(char *buf,u32 *size,u32 *at) {
    if(!*size||*at!=*size)return;
    buf[*size]=0;
    u32 start=*size;
    while(start&&buf[start-1]!=' ')start--;
    const char *match=0;
    char ending=' ';
    u32 typed=*size-start;
    if(!start) {
        for(u32 i=0;i<sizeof(commands)/sizeof(commands[0]);i++)if(prefix(commands[i],buf)) {
            if(match)return;
            match=commands[i];
        }
    } else if(accepts_path(buf,start)) {
        u32 base=*size;
        while(base>start&&buf[base-1]!='/')base--;
        char dir[PATH_CAP],arg[PATH_CAP];
        u32 prefix_len=base-start;
        if(prefix_len>=PATH_CAP)return;
        if(prefix_len)copy(arg,buf+start,prefix_len+1);
        else copy(arg,".",PATH_CAP);
        if(!resolve(arg,dir)||!is_directory(dir))return;
        typed=*size-base;
        for(int i=0;i<FILES;i++)if(fs[i].used&&below(fs[i].name,dir)) {
            const char *name=fs[i].name+len(dir)+(len(dir)>1);
            const char *end=name;
            while(*end&&*end!='/')end++;
            if(*end||!prefix(name,buf+base))continue;
            if(match)return;
            match=name;
            ending=fs[i].used==DIRECTORY?'/':' ';
        }
    }
    if(!match||*size+len(match)-typed+1>=LINE_CAP)return;
    for(const char *p=match+typed;*p;p++) {
        buf[(*size)++]=*p;
        ch(*p);
    }
    buf[(*size)++]=ending;
    ch(ending);
    *at=*size;
}
static void prompt(void) {
    say("misti:");
    say(cwd);
    say("> ");
}
static void shell(void) {
    char buf[LINE_CAP];
    u32 n=0,at=0,history_pos=0;
    int overflow=0;
    prompt();
    for(;;) {
        int c=input();
        if(!c) {
            __asm__ volatile("hlt");
            continue;
        }
        if(c=='\n') {
            while(at<n)ch(buf[at++]);
            ch('\n');
            buf[n]=0;
            if(overflow)line("Command too long");
            else if(n) {
                if(!history_count||!eq(buf,history[(history_count-1)%HISTORY_CAP])) {
                    copy(history[history_count%HISTORY_CAP],buf,LINE_CAP);
                    history_count++;
                }
                if(eq(buf,"history")) {
                    u32 first=history_count>HISTORY_CAP?history_count-HISTORY_CAP:0;
                    for(u32 i=first;i<history_count;i++)line(history[i%HISTORY_CAP]);
                } else command(buf);
            }
            n=at=0;
            overflow=0;
            history_pos=history_count;
            prompt();
        } else if(c==KEY_LEFT||c==KEY_HOME) {
            while(at) {
                cursor_left();
                at--;
                if(c==KEY_LEFT)break;
            }
        } else if(c==KEY_RIGHT||c==KEY_END) {
            while(at<n) {
                ch(buf[at++]);
                if(c==KEY_RIGHT)break;
            }
        } else if(c==KEY_UP||c==KEY_DOWN) {
            u32 first=history_count>HISTORY_CAP?history_count-HISTORY_CAP:0;
            if(c==KEY_UP&&history_pos>first) {
                if(history_pos==history_count) {
                    buf[n]=0;
                    copy(draft,buf,LINE_CAP);
                }
                history_pos--;
            } else if(c==KEY_DOWN&&history_pos<history_count)history_pos++;
            else continue;
            replace_line(buf,&n,&at,history_pos==history_count?draft:history[history_pos%HISTORY_CAP]);
            overflow=0;
        } else if(c=='\t')complete(buf,&n,&at);
        else if((c=='\b'&&at)||(c==KEY_DELETE&&at<n)) {
            if(c=='\b') {
                at--;
                cursor_left();
            }
            for(u32 j=at+1;j<n;j++)buf[j-1]=buf[j];
            n--;
            for(u32 j=at;j<n;j++)ch(buf[j]);
            ch(' ');
            for(u32 j=at;j<=n;j++)cursor_left();
        } else if(c>=32&&c<127) {
            if(n==LINE_CAP-1) {
                overflow=1;
                continue;
            }
            for(u32 j=n;j>at;j--)buf[j]=buf[j-1];
            buf[at++]=(char)c;
            n++;
            ch((char)c);
            for(u32 j=at;j<n;j++)ch(buf[j]);
            for(u32 j=at;j<n;j++)cursor_left();
        }
    }
}
void kmain(void) {
    serial_init();
    clear();
    paging();
    tasks[0].state=RUN;
    copy(tasks[0].name,"shell",20);
    interrupts();
    __asm__ volatile("sti");
    color=0x0c;
    line("       /\\          M I S T I O S");
    line("      /  \\  /\\     Educational operating system");
    line(" ____/    \\/  \\___  Arequipa | v1.0.0");
    color=0x0f;
    line("Kernel ready. Paging active. Type help.");
    mount_volume();
    shell();
}
