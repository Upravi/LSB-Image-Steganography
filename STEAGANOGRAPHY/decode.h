#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>
#include "types.h"

typedef struct _DecodeInfo
{
    char *stego_image_fname;
    FILE *fptr_stego_image;

    char output_fname[100];
    char output_file[100];
    FILE *fptr_output;
    
    unsigned int size_extn_secret_file;
    char extn_secret_file[5];
    long size_secret_file;

} DecodeInfo;


Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);
Status do_decoding(DecodeInfo *decInfo);
Status open_decode_files(DecodeInfo *decInfo);
Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo);
Status decode_secret_file_extn_size(DecodeInfo *decInfo);
Status decode_secret_file_extn(DecodeInfo *decInfo);
Status decode_secret_file_size(DecodeInfo *decInfo);
Status decode_secret_file_data(DecodeInfo *decInfo);
Status decode_byte_to_lsb(char *image_buffer,unsigned char *ch);
Status decode_size_to_lsb(char *image_buffer,unsigned int *value);
Status decode_output_file(DecodeInfo *decInfo);
Status open_output_file(DecodeInfo *decInfo);
#endif


