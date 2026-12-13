#include <stdio.h>
#include <setjmp.h>
#include "jpeglib.h"

static int totalWrite;

typedef struct {
  struct jpeg_destination_mgr pub;
  JOCTET *buffer;
  int bufsize;
} my_destination_mgr;

typedef my_destination_mgr *my_dest_ptr;

typedef struct {
  struct jpeg_source_mgr pub;
  JOCTET *buffer;
  int bufsize;
} my_source_mgr;

typedef my_source_mgr *my_src_ptr;

METHODDEF(void)
init_destination (j_compress_ptr cinfo)
{
  my_dest_ptr dest = (my_dest_ptr) cinfo->dest;

  dest->pub.next_output_byte = dest->buffer;
  dest->pub.free_in_buffer = dest->bufsize;
}

METHODDEF(boolean)
empty_output (j_compress_ptr cinfo)
{
  return FALSE;
}

METHODDEF(void)
term_destination (j_compress_ptr cinfo)
{
  my_dest_ptr dest = (my_dest_ptr) cinfo->dest;

  totalWrite = dest->bufsize - dest->pub.free_in_buffer;
}

METHODDEF(void)
init_source (j_decompress_ptr cinfo)
{
}

METHODDEF(boolean)
fill_input_buffer (j_decompress_ptr cinfo)
{
  my_src_ptr src = (my_src_ptr) cinfo->src;

  src->pub.next_input_byte = src->buffer;
  src->pub.bytes_in_buffer = src->bufsize;

  return TRUE;
}

METHODDEF(void)
skip_input_data (j_decompress_ptr cinfo, long num_bytes)
{
  my_src_ptr src = (my_src_ptr) cinfo->src;

  src->pub.next_input_byte += (size_t) num_bytes;
  src->pub.bytes_in_buffer -= (size_t) num_bytes;
}

METHODDEF(void)
term_source (j_decompress_ptr cinfo)
{
}

GLOBAL(int)
write_JPEG (JSAMPLE *image_buffer, int image_width, int image_height,
            JOCTET *outbuf, int outsize, int quality)
{
  struct jpeg_compress_struct cinfo;
  int pad0;
  struct jpeg_error_mgr jerr;
  int pad1;
  JSAMPROW row_pointer[1];
  my_dest_ptr dest;
  int err;
  int row_stride;
  (void)&pad0;
  (void)&pad1;

  totalWrite = 0;

  cinfo.err = jpeg_std_error(&jerr);
  jpeg_create_compress(&cinfo);

  if (cinfo.dest == NULL) {
    cinfo.dest = (struct jpeg_destination_mgr *)
      (*cinfo.mem->alloc_small) ((j_common_ptr) &cinfo, JPOOL_PERMANENT,
                                 sizeof(my_destination_mgr));
  }
  dest = (my_dest_ptr) cinfo.dest;
  dest->pub.init_destination = init_destination;
  dest->pub.empty_output_buffer = empty_output;
  dest->pub.term_destination = term_destination;
  dest->buffer = outbuf;
  dest->bufsize = outsize;

  cinfo.image_width = image_width;
  cinfo.image_height = image_height;
  cinfo.input_components = 3;
  cinfo.in_color_space = JCS_RGB;

  jpeg_set_defaults(&cinfo);
  jpeg_set_quality(&cinfo, quality, TRUE);
  jpeg_start_compress(&cinfo, TRUE);

  row_stride = image_width * 3;
  err = 0;

  while (cinfo.next_scanline < cinfo.image_height) {
    row_pointer[0] = &image_buffer[cinfo.next_scanline * row_stride];
    if (jpeg_write_scanlines(&cinfo, row_pointer, 1) == 0) {
      err = 1;
      break;
    }
  }

  if (!err) {
    jpeg_finish_compress(&cinfo);
  }
  jpeg_destroy_compress(&cinfo);

  if (!err) {
    return totalWrite;
  } else {
    return 0x7fffffff;
  }
}

struct my_error_mgr {
  struct jpeg_error_mgr pub;
  jmp_buf setjmp_buffer;
};

typedef struct my_error_mgr *my_error_ptr;

METHODDEF(void)
my_error_exit (j_common_ptr cinfo)
{
  my_error_ptr myerr = (my_error_ptr) cinfo->err;

  (*cinfo->err->output_message) (cinfo);

  longjmp(myerr->setjmp_buffer, 1);
}

GLOBAL(int)
read_JPEG (JOCTET *inbuf, int insize, JSAMPLE *outbuf)
{
  struct jpeg_decompress_struct cinfo;
  struct my_error_mgr jerr;
  int pad0;
  JSAMPROW row_pointer[1];
  int pad1;
  my_src_ptr src;
  int row_stride;
  (void)&pad0;
  (void)&pad1;

  cinfo.err = jpeg_std_error(&jerr.pub);
  jerr.pub.error_exit = my_error_exit;

  if (setjmp(jerr.setjmp_buffer)) {
    jpeg_destroy_decompress(&cinfo);
    return 0;
  }

  jpeg_create_decompress(&cinfo);

  if (cinfo.src == NULL) {
    cinfo.src = (struct jpeg_source_mgr *)
      (*cinfo.mem->alloc_small) ((j_common_ptr) &cinfo, JPOOL_PERMANENT,
                                 sizeof(my_source_mgr));
  }
  src = (my_src_ptr) cinfo.src;
  src->pub.init_source = init_source;
  src->pub.fill_input_buffer = fill_input_buffer;
  src->pub.skip_input_data = skip_input_data;
  src->pub.resync_to_restart = jpeg_resync_to_restart;
  src->pub.term_source = term_source;
  src->pub.next_input_byte = inbuf;
  src->pub.bytes_in_buffer = insize;
  src->buffer = inbuf;
  src->bufsize = insize;

  (void) jpeg_read_header(&cinfo, TRUE);
  (void) jpeg_start_decompress(&cinfo);

  row_stride = cinfo.output_width * cinfo.output_components;
  row_pointer[0] = outbuf;

  while (cinfo.output_scanline < cinfo.output_height) {
    JSAMPARRAY buffer = row_pointer;
    (void) jpeg_read_scanlines(&cinfo, buffer, 1);
    row_pointer[0] += row_stride;
  }

  (void) jpeg_finish_decompress(&cinfo);
  jpeg_destroy_decompress(&cinfo);

  return 1;
}
