/* What a coding agent reads from the gallery. */

#include "agent.h"
#include "gallery_steps.h"

#include <stdio.h>
#include <string.h>

int main(void)
{
    static gallery_t gallery; /* The size is that of main.c. */
    start_gallery(&gallery, 1100, 760);
    emp_check(agent_call("get_widget_tree", "{}") && strstr(agent_text(), " switch \"Dark theme\" {\"value\":false}\n") != NULL &&
                  strstr(agent_text(), " button \"Colors\"\n") != NULL && strstr(agent_text(), " label \"background\"\n") != NULL,
              "the agent sees the first page");
    const size_t size = strlen(agent_text());
    (void)printf("The short tree of the first page has %u bytes:\n%s\n", (unsigned int)size, agent_text());
    emp_check(size > 0U && size <= 1500U, "the first page needs 1.5 KB or less");
    agent_end();
    emp_check(emp_test_stop() == EMP_OK, "the test app stops");
    return emp_check_exit_code();
}
