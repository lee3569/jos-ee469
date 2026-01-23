// Simple command-line kernel monitor useful for
// controlling the kernel and exploring the system interactively.
 
#include <inc/stdio.h>
#include <inc/string.h>
#include <inc/memlayout.h>
#include <inc/assert.h>
#include <inc/x86.h>

#include <kern/console.h>
#include <kern/monitor.h>
#include <kern/kdebug.h>

#include <kern/hidden.h>

#define CMDBUF_SIZE	80	// enough for one VGA text line

int
mon_show(int argc, char **argv, struct Trapframe *tf)
{
    // 색상 코드 정의
    // Foreground colors (0-15)
    #define BLACK       0
    #define BLUE        1
    #define GREEN       2
    #define CYAN        3
    #define RED         4
    #define MAGENTA     5
    #define BROWN       6
    #define LIGHT_GRAY  7
    #define DARK_GRAY   8
    #define LIGHT_BLUE  9
    #define LIGHT_GREEN 10
    #define LIGHT_CYAN  11
    #define LIGHT_RED   12
    #define LIGHT_MAGENTA 13
    #define YELLOW      14
    #define WHITE       15
    
    int i;
    
    cprintf("\n");
    
    // 1. 빨간색 줄
    console_set_color(LIGHT_RED, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    // 2. 노란색 줄 (Purdue Gold!)
    console_set_color(YELLOW, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    // 3. 초록색 줄
    console_set_color(LIGHT_GREEN, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    // 4. 시안색 줄
    console_set_color(LIGHT_CYAN, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    // 5. 파란색 줄
    console_set_color(LIGHT_BLUE, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    // 6. 마젠타 줄
    console_set_color(LIGHT_MAGENTA, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    // 7. 흰색 줄
    console_set_color(WHITE, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    cprintf("\n");
    
    // 메시지 (골드 색상으로)
    console_set_color(YELLOW, BLACK);
    cprintf("BOILER UP! - Purdue Pride in Colors!\n");
    
    // 색상 원래대로 복구
    console_set_color(LIGHT_GRAY, BLACK);
    
    return 0;
}

struct Command {
	const char *name;
	const char *desc;
	// return -1 to force monitor to exit
	int (*func)(int argc, char** argv, struct Trapframe* tf);
};

// LAB 1: add your command to here...
static struct Command commands[] = {
	{ "help", "Display this list of commands", mon_help },
	{ "kerninfo", "Display information about the kernel", mon_kerninfo },
	{ "hidden", "Run hidden test cases", exec_hidden_cases},
	{ "show", "Display colorful ASCII art", mon_show },
};

/***** Implementations of basic kernel monitor commands *****/

int
mon_help(int argc, char **argv, struct Trapframe *tf)
{
	int i;

	for (i = 0; i < ARRAY_SIZE(commands); i++)
		cprintf("%s - %s\n", commands[i].name, commands[i].desc);
	return 0;
}

int
mon_kerninfo(int argc, char **argv, struct Trapframe *tf)
{
	extern char _start[], entry[], etext[], edata[], end[];

	cprintf("Special kernel symbols:\n");
	cprintf("  _start                  %08x (phys)\n", _start);
	cprintf("  entry  %08x (virt)  %08x (phys)\n", entry, entry - KERNBASE);
	cprintf("  etext  %08x (virt)  %08x (phys)\n", etext, etext - KERNBASE);
	cprintf("  edata  %08x (virt)  %08x (phys)\n", edata, edata - KERNBASE);
	cprintf("  end    %08x (virt)  %08x (phys)\n", end, end - KERNBASE);
	cprintf("Kernel executable memory footprint: %dKB\n",
		ROUNDUP(end - entry, 1024) / 1024);
	return 0;
}

int
mon_backtrace(int argc, char **argv, struct Trapframe *tf)
{
	// LAB 1: Your code here.
    // HINT 1: use read_ebp().
    // HINT 2: print the current ebp on the first line (not current_ebp[0])
	return 0;
}

int exec_hidden_cases(int argc, char **argv, struct Trapframe *tf) {
	hidden_test_cases();
	return 0;
}

/***** Kernel monitor command interpreter *****/

#define WHITESPACE "\t\r\n "
#define MAXARGS 16

static int
runcmd(char *buf, struct Trapframe *tf)
{
	int argc;
	char *argv[MAXARGS];
	int i;

	// Parse the command buffer into whitespace-separated arguments
	argc = 0;
	argv[argc] = 0;
	while (1) {
		// gobble whitespace
		while (*buf && strchr(WHITESPACE, *buf))
			*buf++ = 0;
		if (*buf == 0)
			break;

		// save and scan past next arg
		if (argc == MAXARGS-1) {
			cprintf("Too many arguments (max %d)\n", MAXARGS);
			return 0;
		}
		argv[argc++] = buf;
		while (*buf && !strchr(WHITESPACE, *buf))
			buf++;
	}
	argv[argc] = 0;

	// Lookup and invoke the command
	if (argc == 0)
		return 0;
	for (i = 0; i < ARRAY_SIZE(commands); i++) {
		if (strcmp(argv[0], commands[i].name) == 0)
			return commands[i].func(argc, argv, tf);
	}
	cprintf("Unknown command '%s'\n", argv[0]);
	return 0;
}

void
monitor(struct Trapframe *tf)
{
	char *buf;

	cprintf("Welcome to the JOS kernel monitor!\n");
	cprintf("Type 'help' for a list of commands.\n");


	while (1) {
		buf = readline("K> ");
		if (buf != NULL)
			if (runcmd(buf, tf) < 0)
				break;
	}
}
