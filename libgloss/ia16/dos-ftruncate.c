/* dos-ftruncate.c basic _ftruncate_r & ftruncate for DOS
 *
 * Copyright (c) 2026 TK Chia
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are
 * met:
 *
 *   * Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 *   * Redistributions in binary form must reproduce the above copyright
 *     notice, this list of conditions and the following disclaimer in the
 *     documentation and/or other materials provided with the distribution.
 *   * Neither the name of the developer(s) nor the names of its
 *     contributors may be used to endorse or promote products derived from
 *     this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS
 * IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED
 * TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A
 * PARTICULAR PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED
 * TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 * PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 * LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 * NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include <sys/types.h>
#include <errno.h>
#include <_syslist.h>
#include <reent.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "dos-fd.h"

int
_ftruncate_r (struct _reent *reent, int fd, off_t new_len)
{
  unsigned diw;
  off_t save_offset, old_len, pad_len;
  int res = 0;

  if (new_len < 0)
    {
      reent->_errno = EINVAL;
      return -1;
    }

  if (dos_ioctl_get_fd_info (reent, fd, &diw) != 0)
    return -1;

  if ((diw & 0x0080u) != 0)
    {					/* character device */
      reent->_errno = EINVAL;
      return -1;
    }

  /* regular file */
  if (dos_lseek (reent, fd, (off_t) 0, 1, &save_offset) != 0
       || dos_lseek (reent, fd, (off_t) 0, 2, &old_len) != 0
       || old_len < 0)
    return -1;

  if (new_len < old_len)
    {
      if (dos_lseek (reent, fd, (off_t) new_len, 0, NULL) != 0
	  || dos_truncate_fd (reent, fd) != 0)
	res = -1;
    }
  else if (new_len > old_len)
    {
      char zeros[BUFSIZ];
      size_t n;
      ssize_t nw;

      memset (zeros, 0, BUFSIZ);
      pad_len = new_len - old_len;
      do
	{
	  n = BUFSIZ < pad_len ? BUFSIZ : pad_len;
	  nw = _write_r (reent, fd, zeros, n);
	  if (nw < 0)
	    {
	      res = -1;
	      break;
	    }
	  else if (nw == 0)
	    {
	      res = -1;
	      reent->_errno = EIO;
	      break;
	    }
	  pad_len -= nw;
	}
      while (pad_len);
    }

  dos_lseek (reent, fd, save_offset, 0, NULL);
  return res;
}

int
ftruncate (int fd, off_t new_len)
{
  return _ftruncate_r (_REENT, fd, new_len);
}
