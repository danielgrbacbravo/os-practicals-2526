
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

int main(void) {
  int number_of_workers = 0;
  scanf("%i", &number_of_workers);
  char **process_descriptions = malloc(number_of_workers * sizeof(char *));

  // Consume the leftover newline after reading number_of_workers
  int c;
  while ((c = getchar()) != '\n' && c != EOF)
    ;

  for (int i = 0; i < number_of_workers; i++) {
    process_descriptions[i] = malloc(100 * sizeof(char));
    fgets(process_descriptions[i], 100, stdin);
    // Remove trailing newline if present
    size_t len = strlen(process_descriptions[i]);
    if (len > 0 && process_descriptions[i][len - 1] == '\n') {
      process_descriptions[i][len - 1] = '\0';
    }
  }
  printf("=== FORK ROSTER ===\n");
  printf("Spawning %i worker(s)\n", number_of_workers);
  fflush(stdout);

  for (int i = 0; i < number_of_workers; i++) {
    pid_t pid = fork();
    if (pid < 0) {
      perror("fork");
      return 1;
    } else if (pid == 0) {
      printf("Worker %i: processing \"%s\"\n", i + 1, process_descriptions[i]);
      fflush(stdout);
      _exit(i + 1);
    } else {
      int status;
      waitpid(pid, &status, 0);
      if (WIFEXITED(status)) {
        printf("Worker %i: finished (exit status %i)\n", i + 1,
               WEXITSTATUS(status));
        fflush(stdout);
      }
    }
  }

  printf("=== SUMMARY ===\n");
  printf("All %i worker(s) completed\n", number_of_workers);
}
