// SPDX-License-Identifier: GPL-3.0-or-later

#include <fcntl.h>
#include <sys/event.h>

#include "abi.h"

int main(void) {
  int q = kqueue();
  int alias = fcntl(q, F_DUPFD_CLOEXEC, 3);
  int copy = dup(alias);
  struct timespec now = {0};
  struct kevent ev;
  EV_SET(&ev, 7, EVFILT_USER, EV_ADD | EV_CLEAR, NOTE_TRIGGER, 0, NULL);
  REC("register via alias", "%d", kevent(alias, &ev, 1, NULL, 0, &now));
  close(alias);
  int other = kqueue();
  dup2(other, q);
  close(other);
  REC("replacement queue", "%d", kevent(q, NULL, 0, &ev, 1, &now));
  REC("last alias", "%d", kevent(copy, NULL, 0, &ev, 1, &now));
  close(copy);
  close(q);
  ABI_END();
  return 0;
}
