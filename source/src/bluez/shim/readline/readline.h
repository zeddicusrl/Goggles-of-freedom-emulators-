/* the small part of readline that btmgmt needs when it gets its command as arguments (this emulator has no readline; btmgmt's own prompt does not work) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef char **rl_completion_func_t(const char *, int, int); typedef char *rl_compentry_func_t(const char *, int); typedef void rl_compdisp_func_t(char **, int, int);
static char *rl_line_buffer = "", *rl_prompt = ""; static int rl_point, rl_end, rl_attempted_completion_over, rl_erase_empty_line;
static rl_completion_func_t *rl_attempted_completion_function; static rl_compdisp_func_t *rl_completion_display_matches_hook;
#define RL_STATE_DONE 0
#define RL_ISSTATE(x) 0
#define rl_set_prompt(x) ((void)0)
#define rl_replace_line(a, b) ((void)0)
#define rl_redisplay() ((void)0)
#define rl_forced_update_display() ((void)0)
#define rl_save_prompt() ((void)0)
#define rl_restore_prompt() ((void)0)
#define rl_copy_text(a, b) strdup("")
#define rl_insert_text(x) ((void)0)
#define rl_crlf() ((void)0)
#define rl_message(...) ((void)0)
#define rl_completion_matches(a, b) ((char **)0)
#define rl_callback_read_char() ((void)0)
#define rl_callback_handler_install(a, b) ((void)0)
#define rl_callback_handler_remove() ((void)0)
