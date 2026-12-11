/* Internal routines for dealing with file descriptors in MS-DOS.
 *
 * Copyright (c) 2018--2026 TK Chia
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

#include <sys/types.h>
#include <reent.h>

/*
 * From Jenner's old dos-fstat.S:
 *
 *	"Many of the fields of struct stat are not applicable for DOS, or
 *	 are complex to compute.  Newlib's makebuf uses fstat to validate
 *	 file descriptors, so we should do that at least.  For now we'll
 *	 just do the `Get Device Information' IOCTL call and fill in the
 *	 fields we can get from that."
 *
 * In addition, Dunkels (et al.)'s ubasic also uses fstat (...) to obtain the
 * size of regular files.  Now, DOS 2+'s file descriptor interface only allows
 * us to query an open file's size if we mess with its file pointer, so it
 * looks like that is what we have to do.  -- tkchia
 */

static inline int
dos_ioctl_get_fd_info (struct _reent *reent, int fd, unsigned *p_diw)
{
  int ret, carry;
  unsigned diw;
  asm volatile ("int $0x21; sbbw %0, %0"
		: "=r" (carry), "=a" (ret), "=d" (diw)
		: "1" (0x4400u), "b" (fd) : "cc");
  if (carry)
    {
      reent->_errno = ret;
      return carry;
    }
  *p_diw = diw;
  return 0;
}

static inline int
dos_lseek (struct _reent *reent, int fd, off_t offset, int whence,
	   off_t *p_new_offset)
{
  int carry;
  unsigned ax, dx;
  asm volatile ("int $0x21; sbbw %0, %0"
		: "=r" (carry), "=a" (ax), "=d" (dx)
		: "1" (0x4200u | (unsigned char) whence), "b" (fd),
		  "c" ((unsigned) (offset >> 16)), "d" ((unsigned) offset)
		: "cc");
  if (carry)
    {
      reent->_errno = (int) ax;
      return carry;
    }
  if (p_new_offset)
    *p_new_offset = (off_t) dx << 16 | ax;
  return 0;
}

static inline int
dos_truncate_fd (struct _reent *reent, int fd)
{
  int ret, carry;
  asm volatile ("int $0x21; sbb %0, %0" :
		"=r" (carry), "=a" (ret) :
		"Rah" ((char)0x40), "b" (fd), "c" (0u) : "cc");
  if (carry)
    {
      reent->_errno = ret;
      return carry;
    }
  return ret;
}
