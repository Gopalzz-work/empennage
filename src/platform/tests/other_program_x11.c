/* A second process that uses the clipboard of the X server. The test process sends commands through a pipe. */

#include "other_program.h"
#include "real_window.h"

#include <X11/Xatom.h>
#include <X11/Xlib.h>

#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { TEXT_MAX = 256, READ_COMMAND = 'r' };

const char *const other_program_repaired_text = "ab";
const char *const other_program_line_end = "\n";

/* --- The second process --- */

typedef struct program {
    Display *display;
    Window window;
    Atom clipboard;
    Atom targets;
    Atom utf8;
    Atom image;
    Atom property;
    other_content_t content;
    int commands; /* pipes */
    int answers;
} program_t;

static const char *text_of(const program_t *program)
{
    static const char *const texts[] = {
        [OTHER_TEXT] = "Gr\xC3\xBC\xC3\x9F \xE2\x82\xAC\xF0\x9F\x98\x80\nb",
        [OTHER_INVALID_TEXT] = "a\xFF\xE2\x82" "b\xF0\x9F",
        [OTHER_IMAGE] = "",
        [OTHER_NOTHING] = "",
    };
    return texts[program->content];
}

/* A different program asks for the content of the clipboard. */
static void answer_request(const program_t *program, const XSelectionRequestEvent *request)
{
    static const unsigned char pixels[] = {0x89, 'P', 'N', 'G'};
    const bool has_image = program->content == OTHER_IMAGE;
    const char *text = text_of(program);
    XEvent answer = {
        .xselection = {.type = SelectionNotify,
                       .requestor = request->requestor,
                       .selection = request->selection,
                       .target = request->target,
                       .property = request->property,
                       .time = request->time},
    };
    if (request->target == program->targets) {
        const Atom targets[] = {program->targets, has_image ? program->image : program->utf8};
        XChangeProperty(program->display, request->requestor, request->property, XA_ATOM, 32, PropModeReplace,
                        (const unsigned char *)targets, 2);
    } else if (request->target == program->image && has_image) {
        XChangeProperty(program->display, request->requestor, request->property, program->image, 8, PropModeReplace,
                        pixels, (int)sizeof(pixels));
    } else if (request->target == program->utf8 && !has_image) {
        XChangeProperty(program->display, request->requestor, request->property, program->utf8, 8, PropModeReplace,
                        (const unsigned char *)text, (int)strlen(text));
    } else {
        answer.xselection.property = None;
    }
    (void)XSendEvent(program->display, request->requestor, False, NoEventMask, &answer);
}

/* Sends the text to the test process. An empty text is the answer if there is no text. */
static void send_text(const program_t *program, const XSelectionEvent *event)
{
    char answer[TEXT_MAX] = "";
    Atom type = None;
    int format = 0;
    unsigned long count = 0;
    unsigned long rest = 0;
    unsigned char *text = NULL;
    if (event->property != None &&
        XGetWindowProperty(program->display, program->window, event->property, 0, TEXT_MAX / 4, True, AnyPropertyType,
                           &type, &format, &count, &rest, &text) == Success &&
        text != NULL) {
        (void)strncpy(answer, (const char *)text, sizeof(answer) - 1U);
        (void)XFree(text);
    }
    if (write(program->answers, answer, sizeof(answer)) != (ssize_t)sizeof(answer)) {
        _exit(1);
    }
}

static void do_command(program_t *program, char command)
{
    if (command == READ_COMMAND) {
        XConvertSelection(program->display, program->clipboard, program->utf8, program->property, program->window,
                          CurrentTime);
        return;
    }
    program->content = (other_content_t)command;
    XSetSelectionOwner(program->display, program->clipboard,
                       program->content == OTHER_NOTHING ? None : program->window, CurrentTime);
    (void)XSync(program->display, False);
    const char answer[TEXT_MAX] = "";
    if (write(program->answers, answer, sizeof(answer)) != (ssize_t)sizeof(answer)) {
        _exit(1);
    }
}

/* Runs until the test process closes its pipe. */
static void run_program(program_t *program)
{
    struct pollfd sources[] = {
        {.fd = program->commands, .events = POLLIN},
        {.fd = ConnectionNumber(program->display), .events = POLLIN},
    };
    for (;;) {
        while (XPending(program->display) > 0) {
            XEvent event;
            (void)XNextEvent(program->display, &event);
            if (event.type == SelectionRequest) {
                answer_request(program, &event.xselectionrequest);
            } else if (event.type == SelectionNotify) {
                send_text(program, &event.xselection);
            }
        }
        (void)XFlush(program->display);
        char command = 0;
        if (poll(sources, 2, -1) < 0) {
            return;
        }
        if (sources[0].revents != 0) {
            if (read(program->commands, &command, 1) != 1) {
                return;
            }
            do_command(program, command);
        }
    }
}

static void start_program(int commands, int answers)
{
    program_t program = {.display = XOpenDisplay(NULL), .commands = commands, .answers = answers};
    if (program.display == NULL) {
        return;
    }
    program.window =
        XCreateSimpleWindow(program.display, DefaultRootWindow(program.display), 0, 0, 1, 1, 0, 0, 0);
    program.clipboard = XInternAtom(program.display, "CLIPBOARD", False);
    program.targets = XInternAtom(program.display, "TARGETS", False);
    program.utf8 = XInternAtom(program.display, "UTF8_STRING", False);
    program.image = XInternAtom(program.display, "image/png", False);
    program.property = XInternAtom(program.display, "EMPENNAGE_TEST", False);
    run_program(&program);
}

/* --- The test process --- */

static pid_t process;
static int command_pipe[2];
static int answer_pipe[2];

const char *other_program_start(void)
{
    /* An X11 program loses its clipboard when it ends, thus the test cannot restore the content of the user. */
    if (getenv("CI") == NULL && getenv("EMP_TEST_CLIPBOARD") == NULL) {
        return "The test destroys the content of the clipboard. Set EMP_TEST_CLIPBOARD=1 if this X server has no user.";
    }
    if (setenv("SDL_VIDEO_DRIVER", "x11", 1) != 0 || pipe(command_pipe) != 0 || pipe(answer_pipe) != 0) {
        return "The system does not permit a second process.";
    }
    process = fork();
    if (process == 0) {
        (void)close(command_pipe[1]);
        (void)close(answer_pipe[0]);
        start_program(command_pipe[0], answer_pipe[1]);
        _exit(0);
    }
    (void)close(command_pipe[0]);
    (void)close(answer_pipe[1]);
    return process > 0 ? NULL : "The system does not permit a second process.";
}

/* The app must handle its events while the other program waits for the clipboard. */
static bool ask(char command, char *answer)
{
    if (write(command_pipe[1], &command, 1) != 1) {
        return false;
    }
    struct pollfd source = {.fd = answer_pipe[0], .events = POLLIN};
    for (int i = 0; i < 200; i++) {
        if (poll(&source, 1, 0) > 0) {
            return read(answer_pipe[0], answer, TEXT_MAX) == TEXT_MAX;
        }
        emp_test_run_window(10);
    }
    return false;
}

bool other_program_write(other_content_t content)
{
    char answer[TEXT_MAX];
    return ask((char)content, answer);
}

bool other_program_read(char *buffer, size_t size)
{
    char answer[TEXT_MAX] = "";
    if (!ask(READ_COMMAND, answer) || answer[0] == '\0' || strlen(answer) >= size) {
        return false;
    }
    (void)memcpy(buffer, answer, strlen(answer) + 1U);
    return true;
}

void other_program_stop(void)
{
    (void)close(command_pipe[1]);
    (void)close(answer_pipe[0]);
    (void)waitpid(process, NULL, 0);
}
