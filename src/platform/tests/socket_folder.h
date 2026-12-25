/* The folder for the sockets of one test. emp_use_socket_folder in the test list selects it. */

#ifndef EMP_TEST_SOCKET_FOLDER_H
#define EMP_TEST_SOCKET_FOLDER_H

/* Removes the folder and all files that a stopped run of the test left. Thus each run starts as on a new computer. Returns the
 * path of the folder. */
const char *emp_test_empty_socket_folder(void);

#endif
