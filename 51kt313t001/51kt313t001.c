#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <sys/time.h>
#include <termios.h>
#include <unistd.h>

#define DIV_BY_100(N) (N*41)/(1 << 12) // or "N / 100"

static uint16_t bps[] = {
  DIV_BY_100(57600), /* default setting */
  DIV_BY_100(115200), /* faster would be a logical choice */
  DIV_BY_100(38400), DIV_BY_100(19200), DIV_BY_100(9600), /* or slower */
  DIV_BY_100(4800), DIV_BY_100(2400), DIV_BY_100(1200),
  DIV_BY_100(300), 0 /* terminated by zero */
};

static void empty_rx_data(int fd)
{
  char buf[1];
  int status;

  while (1) {
    status = read(fd, &buf[0], 1);
    if (status == -1) {
      if (errno == EAGAIN) {
        break;
      }
    }
  }
}

static int modem_io_read(int fd, uint8_t *buf, int nbytes)
{
  return read(fd, buf, nbytes);
}

static int modem_io_write(int fd, uint8_t *buf, int nbytes)
{
  return write(fd, buf, nbytes);
}

static int modem_io(int fd, uint8_t *buf, int nbytes,
                    int nsecs, int (*io_fn)(int, uint8_t *, int))
{
  struct timeval t = {};  
  struct timeval t2 = {};  
  int status;
  int m;

  if (gettimeofday(&t, 0) != 0) {
    fprintf(stderr, "unable to use gettimeofday\n");
    return -1;
  }
  
  for (m = 0; m < nbytes; m++) {
    do {
      if (gettimeofday(&t2, 0) != 0) {
        fprintf(stderr, "unable to use gettimeofday\n");
        return -1;
      }

      if (t2.tv_sec > (t.tv_sec + nsecs)) {
        break;
      }

      status = io_fn(fd, &buf[m], 1);
      if (status == -1) {
        if (errno == EAGAIN) {
          continue;
        }
      }
      if (status == 1) {
        //fprintf(stderr, "io fn success 0x%02x\n", buf[m]); fflush(stderr);
        break;
      }
    } while(1);
  }

  if (m < nbytes) {
    fprintf(stderr, "failed io access %d/%d bytes\n", m, nbytes);
    return -1;
  }

  return 0;
}

static int send_str(int fd, char *str)
{
  return modem_io(fd, (uint8_t *)str, strlen(str), 1, modem_io_write);
}

static int recv_str(int fd, char *expected_str)
{
  uint8_t buf[80] = {};
  int n = strlen(expected_str);

  if (n > (sizeof(buf) - 1)) {
    return -1;
  }

  modem_io(fd, (uint8_t *)&buf[0], sizeof(buf), 1, modem_io_read);
  if (strcmp((char *)&buf[0], expected_str) != 0) {
#if 0    
    fprintf(stderr, "receive data mismatch '%s' vs '%s'\n",
	    (char *)&buf[0], expected_str);
#endif    
    return -1;
  }

  return 0;
}

static int release_modem(int fd)
{
  if (send_str(fd, "ATO\r") != 0) {
    return -1;
  }

  recv_str(fd, "ATO");
  empty_rx_data(fd);
  return 0;
}

static int modem_io_probe_echo(int fd, uint8_t *buf, int nbytes)
{
  empty_rx_data(fd);

  if (send_str(fd, "+") != 0) {
    return 0;
  }

  if (recv_str(fd, "+") != 0) {
    return 0;
  }

  /* success */
  buf[0] = 'Y';
  return 1;
}

static int modem_io_probe(int fd, uint8_t *buf, int nbytes)
{
  empty_rx_data(fd);

  if (send_str(fd, "+++") != 0) {
    return 0;
  }

  if (recv_str(fd, "OK\r\n") != 0) {
    return 0;
  }

  /* success */
  buf[0] = 'Y';
  return 1;
}

static int try_access_modem(int fd, int bps)
{
  struct termios t = {};
  uint8_t buf[1];
  int m;

  if (tcgetattr(fd, &t) != 0) {
    fprintf(stderr, "unable to use tcgetattr()\n");
    return -1;
  }

  cfmakeraw(&t);

  switch (bps) {
#ifdef B115200
  case 115200: cfsetspeed(&t, B115200); break;
#endif
#ifdef B57600
  case 57600: cfsetspeed(&t, B57600); break;
#endif
#ifdef B38400
  case 38400: cfsetspeed(&t, B38400); break;
#endif
#ifdef B19200
  case 19200: cfsetspeed(&t, B19200); break;
#endif
#ifdef B9600
  case 9600: cfsetspeed(&t, B9600); break;
#endif
#ifdef B4800
  case 4800: cfsetspeed(&t, B4800); break;
#endif
#ifdef B2400
  case 2400: cfsetspeed(&t, B2400); break;
#endif
#ifdef B1200
  case 1200: cfsetspeed(&t, B1200); break;
#endif
#ifdef B300
  case 300: cfsetspeed(&t, B300); break;
#endif
  default:
    fprintf(stderr, "unknown baud rate %d\n", bps);
  }

  t.c_cflag &= ~CSTOPB;
  t.c_cflag &= ~PARENB;
  t.c_cflag &= ~PARODD;
  t.c_cflag &= ~CSIZE;
  t.c_cflag |= CS8 | CREAD;
  t.c_cflag |= CLOCAL;
  /* TODO: CRTSCTS */

  t.c_iflag |= IGNBRK;

  if (tcsetattr(fd, TCSANOW, &t) != 0) {
    fprintf(stderr, "unable to use tcsetattr()\n");
    return -1;
  }

  for (m = 0; m < 3; m++) {
    /* send +, see if we get the same char echoed back */
    buf[0] = 'N';
    modem_io_probe_echo(fd, &buf[0], 1);
    if (buf[0] != 'Y') {
      goto enter_mode; /* no response, try entering mode */
    }

    /* invalid response, guess that we might need to exit AT Command mode */
    send_str(fd, "\r");
    empty_rx_data(fd);
    release_modem(fd); /* exit AT Command mode */

  enter_mode:
    /* again send +++, see if we get OK back */
    buf[0] = 'N';
    modem_io_probe(fd, &buf[0], 1);
    if (buf[0] == 'Y') {
      return 0; /* success, we have entered AT Command mode */
    }

    /* try again if needed */
  }

  return -1;
}

static int open_probe_device(char *tty_device, int in_bps, int *out_bps)
{
  int curr_bps = -1;
  int fd;
  int m;

  fd = open(tty_device, O_RDWR | O_NONBLOCK);
  if (fd == -1) {
    fprintf(stderr, "unable to open device %s\n", tty_device);
    return -1;
  }

  if (in_bps) {
    if (try_access_modem(fd, in_bps) == 0) {
      curr_bps = in_bps;
    }
  } else {
    for (m = 0; bps[m]; m++) {
      if (try_access_modem(fd, bps[m] * 100) == 0) {
        curr_bps = bps[m] * 100;
        break;
      }
    }
  }

  if (curr_bps >= 0) {
    *out_bps = curr_bps;
    return fd;
  }

  release_modem(fd);
  close(fd);
  return -1;
}

static void character_io_getch_puts(int fd,
                                    uint8_t (*getch)(void *vp),
                                    void *vp,
                                    int skip_echoed_chars)
{
  char buf[1];
  char getch_res;
  int status;
  int tail_mode = 0;
  int tail_idx = 0;

  empty_rx_data(fd);

  do {
    if (!skip_echoed_chars) {
      status = read(fd, &buf[0], 1);
      if (status == 1) {
        if (tail_mode) {
          if (buf[0] == '\n') {
            fprintf(stdout, " "); /* space separator after ATCMD */ 
            tail_mode++;
          }
        }
        if ((buf[0] != '\n') && (buf[0] != '\r')) {
          fprintf(stdout, "%c", buf[0]);
        }
      }
    }

    switch (tail_mode) {
    case 0:
      getch_res = getch(vp);
      if (getch_res != '\0') {
        write(fd, &getch_res, 1);
      } else {
        tail_mode = 1;
      }
      break;

    case 3:
      fprintf(stdout, "\n"); /* one line per command */
      fflush(stdout);
      return;

    default:
      if (tail_idx == 0) {
        status = write(fd, "\n", 1);
        if (status == 1) {
          tail_idx++;
        }
      } else if (tail_idx == 1) {
        status = write(fd, "\r", 1);
        if (status == 1) {
          tail_idx++;
        }
      }
      if ((tail_idx == 2) && skip_echoed_chars) {
        return; /* wait for echo only when in AT command mode */
      }
    }
  } while(1);
}

typedef struct {
  char *str;
  int idx;
} getch_str_param_t;

static uint8_t getch_str(void *vp)
{
  getch_str_param_t *gpt = vp;
  uint8_t ret;

  ret = gpt->str[gpt->idx];

  if (ret != '\0') {
    gpt->idx++;
  }

  return ret;
}

static void character_io_puts(int fd, char *str)
{
  getch_str_param_t p = {};

  p.str = str;

  character_io_getch_puts(fd, getch_str, &p, 0);
}

typedef struct {
  int fd;
} getch_fd_param_t;

static uint8_t getch_fd(void *vp)
{
  getch_fd_param_t *gpt = vp;
  uint8_t ret;
  char buf[1];
  int status;

  status = read(gpt->fd, &buf[0], 1);
  if (status == 1) {
    ret = buf[0];
  } else {
    ret = '\0';
  }

  return ret;
}

static void character_io_fd_stdin(int fd, int modem_released)
{
  getch_fd_param_t p = {};

  p.fd = STDIN_FILENO;

  character_io_getch_puts(fd, getch_fd, &p, modem_released);
}

static void character_io_follow(int fd)
{
  char buf[1];
  int status;

  do {
      status = read(fd, &buf[0], 1);
      if (status == 1) {
        fprintf(stdout, "%c", buf[0]);
        fflush(stdout);
      }
  } while(1);
}

int main(int argc, char **argv)
{
  int bps = 0;
  int fd;
  int m;
  int modem_released = 0;

  if (argc >= 2) {
    fd = open_probe_device(argv[1], 0, &bps);
    if (fd == -1) {
      exit(1);
    }
#if 0
    fprintf(stdout, "%s: successful probe of %s at %d bps\n",
            argv[0], argv[1], bps);
#endif
    if (argc > 2) {
      for (m = 2; m < argc; m++) {
        if (strcmp(argv[m], "-") == 0) {
          character_io_fd_stdin(fd, modem_released);
        } else {
          if (strcmp(argv[m], "-r") == 0) {
            release_modem(fd);
            modem_released = 1;
          } else {
            if (strcmp(argv[m], "-f") == 0) {
              character_io_follow(fd);
            } else {
              character_io_puts(fd, argv[m]);
	    }
          }
	}
      }
    } else {
      character_io_puts(fd, "ATI");
      character_io_puts(fd, "ATS0?"); /* FORMAT */
      character_io_puts(fd, "ATS1?"); /* SERIAL_SPEED */
      character_io_puts(fd, "ATS2?"); /* AIR_SPEED */
      character_io_puts(fd, "ATS3?"); /* NETID */
      character_io_puts(fd, "ATS4?"); /* TXPOWER */
      character_io_puts(fd, "ATS5?"); /* ECC */
      character_io_puts(fd, "ATS6?"); /* MAVLINK */
      character_io_puts(fd, "ATS7?"); /* OPPRESEND */
      character_io_puts(fd, "ATS8?"); /* MIN_FREQ */
      character_io_puts(fd, "ATS9?"); /* MAX_FREQ */
      character_io_puts(fd, "ATS10?"); /* NUM_CHANNELS */
      character_io_puts(fd, "ATS11?"); /* DUTY_CYCLE */
      character_io_puts(fd, "ATS12?"); /* LBT_RSSI */
      character_io_puts(fd, "ATS13?"); /* MANCHESTER */
      character_io_puts(fd, "ATS14?"); /* RTSCTS */
      character_io_puts(fd, "ATS15?"); /* MAX_WINDOW */
    }
    if (!modem_released) {
      release_modem(fd);
    }
    close(fd);
    exit(0);
  }
  fprintf(stderr, "%s: usage %s tty-device [-r] [-f] [-] [ATCMD0 [ATCMDN]]\n",
          argv[0], argv[0]);
  exit(0);
}
