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
#include <kern/trap.h>
#include <kern/hidden.h>
#include <kern/env.h>

#define CMDBUF_SIZE	80	// enough for one VGA text line





//LLMPROMPT: Create a new command "show" that, when executed, displays an ASCII art of colors using Purdue colors
int
mon_show(int argc, char **argv, struct Trapframe *tf)
{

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
    
    console_set_color(LIGHT_RED, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    console_set_color(YELLOW, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    console_set_color(LIGHT_GREEN, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    console_set_color(LIGHT_CYAN, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    console_set_color(LIGHT_BLUE, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    console_set_color(LIGHT_MAGENTA, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    console_set_color(WHITE, BLACK);
    for (i = 0; i < 60; i++) cprintf("-");
    cprintf("\n");
    
    cprintf("\n");
    
    console_set_color(YELLOW, BLACK);
    cprintf("BOILER UP! - Purdue Pride in Colors!\n");
    
    console_set_color(LIGHT_GRAY, BLACK);
    
    return 0;
}

int
mon_si(int argc, char **argv, struct Trapframe *tf)
{
	if(tf == NULL) {
		cprintf("No trapframe\n");
		return 0;
	}
	cprintf("Single stepping: eip=0x%08x\n", tf->tf_eip);
	tf->tf_eflags |= FL_TF;
	curenv->env_tf.tf_eflags |= FL_TF;
	return -1;
}

struct Command {
	const char *name;
	const char *desc;
	// return -1 to force monitor to exit
	int (*func)(int argc, char** argv, struct Trapframe* tf);
};
int exec_hidden_cases(int argc, char **argv, struct Trapframe *tf);

// LAB 1: add your command to here...
static struct Command commands[] = {
	{ "help", "Display this list of commands", mon_help },
	{ "kerninfo", "Display information about the kernel", mon_kerninfo },
	{ "hidden", "Run hidden test cases", exec_hidden_cases},
    { "show", "Display colorful ASCII art", mon_show },
    { "backtrace", "Show the backtrace of the current kernel stack", mon_backtrace },
	{ "si", "Single step one instruction", mon_si },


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
    uint32_t ebp = read_ebp();

    cprintf("Stack backtrace:\n");
    while (ebp != 0) {
        uint32_t eip = *((uint32_t *)ebp + 1);

        cprintf("  ebp %08x  eip %08x  args", ebp, eip);
        for (int i = 0; i < 5; i++) {
            cprintf(" %08x", *((uint32_t *)ebp + 2 + i));
        }
        cprintf("\n");
		struct Eipdebuginfo info;
		uintptr_t lookup = eip - 1;

		if (debuginfo_eip(lookup, &info) == 0) {
			cprintf("         %s:%d: %.*s+%u\n",
					info.eip_file, info.eip_line,
					info.eip_fn_namelen, info.eip_fn_name,
					(uint32_t)(lookup - info.eip_fn_addr));
		} else {
			cprintf("         <unknown>\n");
		}

        ebp = *((uint32_t *)ebp);   // follow saved ebp chain
    }
    return 0;
}
int
exec_hidden_cases(int argc, char **argv, struct Trapframe *tf)
{
    ////hidden_test_cases();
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

	if (tf != NULL)
		print_trapframe(tf);

	while (1) {
		buf = readline("K> ");
		if (buf != NULL)
			if (runcmd(buf, tf) < 0)
				break;
	}
}

