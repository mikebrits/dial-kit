// Stand in for the dial on a pseudo-terminal. Start with 7 physical clicks.
#include "model.h"
#include "link.h"
#include <cstdio>

int main() {
  Scores model;
  model.apply(7, -1, -1);
  dial::LineReader line;
  char response[96];
  for (int ch; (ch = std::getchar()) != EOF;) {
    if (!line.push(char(ch))) continue;
    if (!model.exchange(line.data, response, sizeof(response))) continue;
    std::printf("%s\r\n", response);
    std::fflush(stdout);
  }
}
