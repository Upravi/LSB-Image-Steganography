#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "types.h"
#include <stddef.h>
#include "common.h"


Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
   char *extn = strrchr(argv[2],'.');
   if((extn == NULL) || strcmp(extn,".bmp") != 0)
   {
           printf("Invalid input image extension.\n");
           return e_failure;
   }
   decInfo->stego_image_fname = argv[2];

    if (argv[3] == NULL)
    {
	    strcpy(decInfo->output_fname, "output");
    }
    else
    {
     char temp[30];
     int j;
    for(j=0;argv[3][j];j++)
    {
	    if(argv[3][j] == '.')
		    break;
	    else
	        temp[j] = argv[3][j];
    }
    temp[j] = '\0';
    strcpy(decInfo->output_fname, temp);
    }

   return e_success;
}

Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image =
        fopen(decInfo->stego_image_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
    {
        perror("Error opening stego image");
        return e_failure;
    }

    return e_success;
}

Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    char buffer[8];
    fseek(decInfo->fptr_stego_image,54,SEEK_SET);

     for (int i = 0; magic_string[i]; i++)
    {
        // Step 1: Read 8 bytes from stego image
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            fprintf(stderr, "Error: Unable to read 8 bytes\n");
            return e_failure;
        }

        unsigned char ch = 0;

	if (decode_byte_to_lsb(buffer, &ch) != e_success)
	{
    	return e_failure;
	}
        if (ch != magic_string[i])
        {
            printf("Magic string does not match\n");
            return e_failure;
        }
    }

    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
     char buffer[32];


    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
    {
        fprintf(stderr, "Unable to read image data\n");
        return e_failure;
    }

    unsigned int file_size = 0;
    if (decode_size_to_lsb(buffer,&file_size) != e_success)
    {
        return e_failure;
    }
    
    decInfo->size_secret_file = file_size;

    

    return e_success;
}
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];

    if(fread(buffer,1,32,decInfo->fptr_stego_image) != 32)
    {
          fprintf(stderr, "Error: Unable to read 32 bytes\n");
          return e_failure;
    }
    unsigned int value =0;
    if(decode_size_to_lsb(buffer , &value) != e_success)
    {
          return e_failure;
    }
    decInfo->size_extn_secret_file = value;
    
    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char buffer[8];

    for (size_t i = 0; i < decInfo->size_extn_secret_file; i++)
    {
            if(fread(buffer ,1,8,decInfo->fptr_stego_image) != 8)
            {
                    fprintf(stderr, "Error: Unable to read 8 bytes\n");
                    return e_failure;
            }
	    unsigned char ext_char = 0;
            if(decode_byte_to_lsb(buffer,&ext_char) != e_success)
            {
                    return e_failure;
            }
	    decInfo->extn_secret_file[i] = ext_char;

    }
    decInfo->extn_secret_file[decInfo->size_extn_secret_file] = '\0';
    return e_success;

}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
     char image_buffer[8];
    

    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
      
        if (fread(image_buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            fprintf(stderr, "Unable to read image data\n");
            return e_failure;
        }
        unsigned char secret_data = 0;
        if (decode_byte_to_lsb(image_buffer, &secret_data) != e_success)
        {
            return e_failure;
        }
	fwrite(&secret_data, 1, 1, decInfo->fptr_output);

    }

    return e_success;
}

Status decode_byte_to_lsb(char *image_buffer,unsigned char *ch)
{
    unsigned char value = 0;
    for (int i = 0; i < 8; i++)
    {
        value = (value << 1) | ((unsigned char)image_buffer[i] & 1);
    }
    
    *ch = value;
    return e_success;
}

Status decode_size_to_lsb(char *image_buffer,unsigned int *value)
{
    unsigned int val = 0;
    for (int i = 0; i < 32; i++)
    {
        val = (val << 1) | ((unsigned int)image_buffer[i] & 1);
    }

    *value = val;
    return e_success;
}

Status decode_output_file(DecodeInfo *decInfo)
{
    strcpy(decInfo->output_file, decInfo->output_fname);

    strcat(decInfo->output_file, decInfo->extn_secret_file);

    return e_success;
}

Status open_output_file(DecodeInfo *decInfo)
{
    if (decode_output_file(decInfo) != e_success)
    {
        return e_failure;
    }

    decInfo->fptr_output = fopen(decInfo->output_file, "wb");

    if (decInfo->fptr_output == NULL)
    {
        perror("Error opening output file");
        return e_failure;
    }

    printf("Output file created: %s\n", decInfo->output_file);

    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
     if (open_decode_files(decInfo) != e_success)
        return e_failure;

    if (decode_magic_string(MAGIC_STRING, decInfo) != e_success)
        return e_failure;

    if (decode_secret_file_extn_size(decInfo) != e_success)
        return e_failure;

    if (decode_secret_file_extn(decInfo) != e_success)
        return e_failure;

    if (decode_secret_file_size(decInfo) != e_success)
        return e_failure;

    if (open_output_file(decInfo) != e_success)
        return e_failure;

    if (decode_secret_file_data(decInfo) != e_success)
        return e_failure;


    fclose(decInfo->fptr_output);
    fclose(decInfo->fptr_stego_image);

    return e_success;
}

