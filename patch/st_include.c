/* Patches */
#include "casefold.c"
#include "externalpipe.c"
#include "keyboardselect_st.c"
#include "newterm.c"
#include "instaspawn.c"
#include "osc7.c"
#include "osc8_st.c"
#include "scrollback.c"

/* Throw away the shell started in advance, when another directory is wanted. */
void
ttyprewarm_discard(void)
{
	signal(SIGCHLD, SIG_DFL);	/* st's handler would exit with the shell */
	kill(-pid, SIGKILL);
	kill(pid, SIGKILL);
	while (waitpid(pid, NULL, 0) < 0 && errno == EINTR)
		;
	close(cmdfd);
	close(csdfd);
	treset();
}
