/* dos-fstatr.c basic _fstat_r for DOS
 *
 * Copyright (c) 2018--2021 TK Chia
 *
 * The authors hereby grant permission to use, copy, modify, distribute,
 * and license this software and its documentation for any purpose, provided
 * that existing copyright notices are retained in all copies and that this
 * notice is included verbatim in any distributions. No written agreement,
 * license, or royalty fee is required for any of the authorized uses.
 * Modifications to this software may be copyrighted by their authors
 * and need not follow the licensing terms described here, provided that
 * the new terms are clearly indicated on the first page of each file where
 * they apply.
 */

#include <string.h>
#include <time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <_syslist.h>
#include <reent.h>
#include "dos-fd.h"

extern time_t __msdos_cvt_file_time (unsigned, unsigned);

static time_t
dos_get_fd_mtime (struct _reent *reent, int fd)
{
  int ret, carry;
  unsigned cx, dx;

  asm volatile ("int $0x21; sbbw %0, %0"
		: "=r" (carry), "=a" (ret), "=c" (cx), "=d" (dx)
		: "1" (0x5700u), "b" (fd)
		: "cc");
  if (carry)
    {
      reent->_errno = ret;
      return carry;
    }

  return __msdos_cvt_file_time (dx, cx);
}

int
_fstat_r (struct _reent *reent, int fd, struct stat * restrict buf)
{
  unsigned diw;
  off_t save_offset, eof_offset;

  memset (buf, 0, sizeof *buf);

  if (dos_ioctl_get_fd_info (reent, fd, &diw) != 0)
    return -1;

  if ((diw & 0x0080u) != 0)
    {					/* character device */
      buf->st_mode = S_IFCHR | S_IRWXU | S_IRWXG | S_IRWXO;
      buf->st_rdev = diw;		/* just stash the whole device
					   information word */
    }
  else
    {					/* regular file */
      if (dos_lseek (reent, fd, (off_t) 0, 1, &save_offset) != 0
	  || dos_lseek (reent, fd, (off_t) 0, 2, &eof_offset) != 0)
	return -1;			/* if we cannot get the file size,
					   return with an error rather than
					   silently returning a 0 file size */

      dos_lseek (reent, fd, save_offset, 0, NULL);
      buf->st_size = eof_offset;

      buf->st_mode = S_IFREG | S_IRWXU | S_IRWXG | S_IRWXO;
      buf->st_dev = diw & 0x3fu;
    }

  buf->st_mtime = buf->st_atime = buf->st_ctime = dos_get_fd_mtime (reent, fd);
  buf->st_nlink = 1;
  return 0;
}
