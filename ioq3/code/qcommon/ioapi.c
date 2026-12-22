/* ioapi.c -- IO base function header for compress/uncompress .zip
   files using zlib + zip or unzip API

   Version 1.01e, February 12th, 2005

   Copyright (C) 1998-2005 Gilles Vollant
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef USE_INTERNAL_ZLIB
#include "zlib.h"
#else
#include <zlib.h>
#endif

#include "ioapi.h"



/* I've found an old Unix (a SunOS 4.1.3_U1) without all SEEK_* defined.... */

#ifndef SEEK_CUR
#define SEEK_CUR    1
#endif

#ifndef SEEK_END
#define SEEK_END    2
#endif

#ifndef SEEK_SET
#define SEEK_SET    0
#endif

voidpf ZCALLBACK fopen_file_func OF((
   voidpf opaque,
   const char* filename,
   int mode));

uLong ZCALLBACK fread_file_func OF((
   voidpf opaque,
   voidpf stream,
   void* buf,
   uLong size));

uLong ZCALLBACK fwrite_file_func OF((
   voidpf opaque,
   voidpf stream,
   const void* buf,
   uLong size));

long ZCALLBACK ftell_file_func OF((
   voidpf opaque,
   voidpf stream));

long ZCALLBACK fseek_file_func OF((
   voidpf opaque,
   voidpf stream,
   uLong offset,
   int origin));

int ZCALLBACK fclose_file_func OF((
   voidpf opaque,
   voidpf stream));

int ZCALLBACK ferror_file_func OF((
   voidpf opaque,
   voidpf stream));


voidpf ZCALLBACK fopen_file_func (opaque, filename, mode)
   voidpf opaque;
   const char* filename;
   int mode;
{
    FILE* file = NULL;
    const char* mode_fopen = NULL;
    if ((mode & ZLIB_FILEFUNC_MODE_READWRITEFILTER)==ZLIB_FILEFUNC_MODE_READ)
        mode_fopen = "rb";
    else
    if (mode & ZLIB_FILEFUNC_MODE_EXISTING)
        mode_fopen = "r+b";
    else
    if (mode & ZLIB_FILEFUNC_MODE_CREATE)
        mode_fopen = "wb";

    if ((filename!=NULL) && (mode_fopen != NULL))
        file = fopen(filename, mode_fopen);
    return file;
}


uLong ZCALLBACK fread_file_func (opaque, stream, buf, size)
   voidpf opaque;
   voidpf stream;
   void* buf;
   uLong size;
{
    uLong ret;
    ret = (uLong)fread(buf, 1, (size_t)size, (FILE *)stream);
    return ret;
}


uLong ZCALLBACK fwrite_file_func (opaque, stream, buf, size)
   voidpf opaque;
   voidpf stream;
   const void* buf;
   uLong size;
{
    uLong ret;
    ret = (uLong)fwrite(buf, 1, (size_t)size, (FILE *)stream);
    return ret;
}

long ZCALLBACK ftell_file_func (opaque, stream)
   voidpf opaque;
   voidpf stream;
{
    long ret;
    ret = ftell((FILE *)stream);
    return ret;
}

long ZCALLBACK fseek_file_func (opaque, stream, offset, origin)
   voidpf opaque;
   voidpf stream;
   uLong offset;
   int origin;
{
    int fseek_origin=0;
    long ret;
    switch (origin)
    {
    case ZLIB_FILEFUNC_SEEK_CUR :
        fseek_origin = SEEK_CUR;
        break;
    case ZLIB_FILEFUNC_SEEK_END :
        fseek_origin = SEEK_END;
        break;
    case ZLIB_FILEFUNC_SEEK_SET :
        fseek_origin = SEEK_SET;
        break;
    default: return -1;
    }
    ret = 0;
    fseek((FILE *)stream, offset, fseek_origin);
    return ret;
}

int ZCALLBACK fclose_file_func (opaque, stream)
   voidpf opaque;
   voidpf stream;
{
    int ret;
    ret = fclose((FILE *)stream);
    return ret;
}

int ZCALLBACK ferror_file_func (opaque, stream)
   voidpf opaque;
   voidpf stream;
{
    int ret;
    ret = ferror((FILE *)stream);
    return ret;
}

#ifdef __riscos__
/* RISC OS port: unzip reads each file's headers in a pk3 a byte at a time,
   seeking before each header. Through stdio that was about 800,000 freads
   and 18,000 seeks a level load, and every seek is a SWI and drops stdio's
   buffer, so the next byte is another SWI. SWIs are cheap on a Pi but dear
   when RISC OS is emulated (RoMac, RoWin, RISC OS on Linux). So a pk3 is read
   through a cache of 4 KB blocks: seeking only moves a position, and small
   reads are copied from the cache; only a block not in it is read from the
   file. Reads of RISCOS_ZIP_DIRECT bytes or more (file data) go straight to
   the file, as before. The bytes read are the same. */
#define RISCOS_ZIP_BLOCK 4096
#define RISCOS_ZIP_BLOCKS 64		/* up to 256 KB a pk3, allocated as used */
#define RISCOS_ZIP_DIRECT 16384

typedef struct {
    long start;			/* the block's offset in the file; -1: unused */
    long len;			/* bytes in it (less at the end of the file) */
    unsigned long used;		/* when last used, for replacing the oldest */
    unsigned char *data;
} riscos_zip_block;

typedef struct {
    FILE *file;
    long size;			/* the file's length */
    long pos;			/* where the next read starts */
    int error;
    unsigned long clock;
    riscos_zip_block blocks[RISCOS_ZIP_BLOCKS];
} riscos_zip_file;

static voidpf ZCALLBACK riscos_zip_open (voidpf opaque, const char* filename, int mode)
{
    riscos_zip_file *z;
    FILE *file;
    int i;

    (void)opaque;
    /* unzip only reads; writing isn't supported here */
    if (filename == NULL || (mode & ZLIB_FILEFUNC_MODE_READWRITEFILTER) != ZLIB_FILEFUNC_MODE_READ)
        return NULL;
    file = fopen(filename, "rb");
    if (file == NULL)
        return NULL;
    z = (riscos_zip_file *)calloc(1, sizeof(*z));
    if (z == NULL)
    {
        fclose(file);
        return NULL;
    }
    z->file = file;
    setvbuf(file, NULL, _IONBF, 0);	/* the blocks are the buffer */
    if (fseek(file, 0, SEEK_END) != 0 || (z->size = ftell(file)) < 0)
        z->size = 0;
    for (i = 0; i < RISCOS_ZIP_BLOCKS; i++)
        z->blocks[i].start = -1;
    return z;
}

/* The block holding offset pos (pos < size), read from the file if need be */
static riscos_zip_block *riscos_zip_block_at (riscos_zip_file *z, long pos)
{
    long start = pos - pos % RISCOS_ZIP_BLOCK;
    riscos_zip_block *b, *oldest = &z->blocks[0];
    int i;

    for (i = 0; i < RISCOS_ZIP_BLOCKS; i++)
    {
        b = &z->blocks[i];
        if (b->start == start)
        {
            b->used = ++z->clock;
            return b;
        }
        if (b->start < 0 || (oldest->start >= 0 && b->used < oldest->used))
            oldest = b;
    }
    b = oldest;
    if (b->data == NULL && (b->data = (unsigned char *)malloc(RISCOS_ZIP_BLOCK)) == NULL)
        return NULL;
    b->start = -1;
    b->len = z->size - start < RISCOS_ZIP_BLOCK ? z->size - start : RISCOS_ZIP_BLOCK;
    if (fseek(z->file, start, SEEK_SET) != 0 ||
        fread(b->data, 1, (size_t)b->len, z->file) != (size_t)b->len)
    {
        z->error = 1;
        return NULL;
    }
    b->start = start;
    b->used = ++z->clock;
    return b;
}

static uLong ZCALLBACK riscos_zip_read (voidpf opaque, voidpf stream, void* buf, uLong size)
{
    riscos_zip_file *z = (riscos_zip_file *)stream;
    unsigned char *out = (unsigned char *)buf;
    uLong done = 0;

    (void)opaque;
    if (z->pos >= z->size)
        return 0;
    if (size > (uLong)(z->size - z->pos))
        size = (uLong)(z->size - z->pos);
    if (size >= RISCOS_ZIP_DIRECT)
    {
        if (fseek(z->file, z->pos, SEEK_SET) != 0)
        {
            z->error = 1;
            return 0;
        }
        done = (uLong)fread(out, 1, (size_t)size, z->file);
        if (done != size)
            z->error = 1;
        z->pos += done;
        return done;
    }
    while (done < size)
    {
        riscos_zip_block *b = riscos_zip_block_at(z, z->pos);
        long from, n;

        if (b == NULL)
            break;
        from = z->pos - b->start;
        n = b->len - from;
        if (n > (long)(size - done))
            n = (long)(size - done);
        memcpy(out + done, b->data + from, (size_t)n);
        done += n;
        z->pos += n;
    }
    return done;
}

static uLong ZCALLBACK riscos_zip_write (voidpf opaque, voidpf stream, const void* buf, uLong size)
{
    (void)opaque; (void)stream; (void)buf; (void)size;
    return 0;
}

static long ZCALLBACK riscos_zip_tell (voidpf opaque, voidpf stream)
{
    (void)opaque;
    return ((riscos_zip_file *)stream)->pos;
}

/* Like fseek_file_func, it always reports success */
static long ZCALLBACK riscos_zip_seek (voidpf opaque, voidpf stream, uLong offset, int origin)
{
    riscos_zip_file *z = (riscos_zip_file *)stream;

    (void)opaque;
    switch (origin)
    {
    case ZLIB_FILEFUNC_SEEK_CUR :
        z->pos += (long)offset;
        break;
    case ZLIB_FILEFUNC_SEEK_END :
        z->pos = z->size + (long)offset;
        break;
    case ZLIB_FILEFUNC_SEEK_SET :
        z->pos = (long)offset;
        break;
    default: return -1;
    }
    return 0;
}

static int ZCALLBACK riscos_zip_close (voidpf opaque, voidpf stream)
{
    riscos_zip_file *z = (riscos_zip_file *)stream;
    int ret, i;

    (void)opaque;
    ret = fclose(z->file);
    for (i = 0; i < RISCOS_ZIP_BLOCKS; i++)
        free(z->blocks[i].data);
    free(z);
    return ret;
}

static int ZCALLBACK riscos_zip_error (voidpf opaque, voidpf stream)
{
    riscos_zip_file *z = (riscos_zip_file *)stream;

    (void)opaque;
    return z->error || ferror(z->file);
}
#endif

void fill_fopen_filefunc (pzlib_filefunc_def)
  zlib_filefunc_def* pzlib_filefunc_def;
{
    pzlib_filefunc_def->zopen_file = fopen_file_func;
    pzlib_filefunc_def->zread_file = fread_file_func;
    pzlib_filefunc_def->zwrite_file = fwrite_file_func;
    pzlib_filefunc_def->ztell_file = ftell_file_func;
    pzlib_filefunc_def->zseek_file = fseek_file_func;
    pzlib_filefunc_def->zclose_file = fclose_file_func;
    pzlib_filefunc_def->zerror_file = ferror_file_func;
    pzlib_filefunc_def->opaque = NULL;
#ifdef __riscos__
    pzlib_filefunc_def->zopen_file = riscos_zip_open;
    pzlib_filefunc_def->zread_file = riscos_zip_read;
    pzlib_filefunc_def->zwrite_file = riscos_zip_write;
    pzlib_filefunc_def->ztell_file = riscos_zip_tell;
    pzlib_filefunc_def->zseek_file = riscos_zip_seek;
    pzlib_filefunc_def->zclose_file = riscos_zip_close;
    pzlib_filefunc_def->zerror_file = riscos_zip_error;
#endif
}
