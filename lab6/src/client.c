#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <getopt.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <pthread.h>
#include "math_lib.h"
struct Server {
  char ip[255];
  int port;
};

struct ClientArgs {
    uint64_t begin;
    uint64_t end;
    uint64_t mod;
    struct Server server;
};



bool ConvertStringToUI64(const char *str, uint64_t *val) {
  char *end = NULL;
  errno = 0; 
  unsigned long long i = strtoull(str, &end, 10);
  if (errno != 0) return false;
  *val = i;
  return true;
}

// Функция для потока/процесса, который общается с одним сервером
void* WorkerThread(void* arg) {
    struct ClientArgs* c_args = (struct ClientArgs*)arg;
    uint64_t* result = malloc(sizeof(uint64_t));
    *result = 0; // Значение по умолчанию, если произойдет ошибка

    struct hostent *hostname = gethostbyname(c_args->server.ip);
    if (hostname == NULL) return (void*)result;

    struct sockaddr_in server;
    server.sin_family = AF_INET;
    server.sin_port = htons(c_args->server.port);
    server.sin_addr.s_addr = *((unsigned long *)hostname->h_addr);

    int sck = socket(AF_INET, SOCK_STREAM, 0);
    if (sck < 0) return (void*)result;

    if (connect(sck, (struct sockaddr *)&server, sizeof(server)) < 0) {
        close(sck);
        return (void*)result;
    }

    char task[sizeof(uint64_t) * 3];
    memcpy(task, &c_args->begin, sizeof(uint64_t));
    memcpy(task + sizeof(uint64_t), &c_args->end, sizeof(uint64_t));
    memcpy(task + 2 * sizeof(uint64_t), &c_args->mod, sizeof(uint64_t));

    if (send(sck, task, sizeof(task), 0) < 0) {
        close(sck);
        return (void*)result;
    }

    char response[sizeof(uint64_t)];
    if (recv(sck, response, sizeof(response), 0) < 0) {
        close(sck);
        return (void*)result;
    }

    memcpy(result, response, sizeof(uint64_t));
    close(sck);
    return (void*)result;
}

int main(int argc, char **argv) {
  uint64_t k = 0, mod = 0;
  char servers_file[255] = {'\0'};

  while (true) {
    static struct option options[] = {{"k", required_argument, 0, 0},
                                      {"mod", required_argument, 0, 0},
                                      {"servers", required_argument, 0, 0},
                                      {0, 0, 0, 0}};
    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);
    if (c == -1) break;

    switch (c) {
      case 0:
        switch (option_index) {
          case 0: ConvertStringToUI64(optarg, &k); break;
          case 1: ConvertStringToUI64(optarg, &mod); break;
          case 2: strncpy(servers_file, optarg, 254); break;
        }
        break;
    }
  }

  if (k == 0 || mod == 0 || !strlen(servers_file)) {
    fprintf(stderr, "Using: %s --k 1000 --mod 5 --servers /path/to/file\n", argv[0]);
    return 1;
  }

  // Чтение серверов из файла
  FILE *f = fopen(servers_file, "r");
  if (!f) { perror("fopen"); return 1; }
  
  struct Server servers[100];
  int servers_num = 0;
  char line[255];
  while (fgets(line, sizeof(line), f) && servers_num < 100) {
      line[strcspn(line, "\n")] = 0; // Убираем \n
      if (strlen(line) == 0) continue;
      char *colon = strchr(line, ':');
      if (colon) {
          *colon = '\0';
          strncpy(servers[servers_num].ip, line, 254);
          servers[servers_num].port = atoi(colon + 1);
          servers_num++;
      }
  }
  fclose(f);

  if (servers_num == 0) { printf("No servers found\n"); return 1; }

  struct ClientArgs args[servers_num];
  pthread_t threads[servers_num];
  
  // Распределение работы (нарезка факториала) между серверами
  uint64_t chunk_size = k / servers_num;

  for (int i = 0; i < servers_num; i++) {
      args[i].begin = i * chunk_size + 1;
      args[i].end = (i == servers_num - 1) ? k : (i + 1) * chunk_size;
      args[i].mod = mod;
      args[i].server = servers[i];
      
      // Запускаем отдельный поток для каждого сервера
      if (pthread_create(&threads[i], NULL, WorkerThread, (void*)&args[i]) != 0) {
          printf("Error creating thread\n");
          return 1;
      }
  }

  uint64_t total = 1;
  for (int i = 0; i < servers_num; i++) {
      uint64_t *result = NULL;
      pthread_join(threads[i], (void**)&result);
      total = MultModulo(total, *result, mod);
      free(result);
  }

  printf("answer: %llu\n", total);
  return 0;
}