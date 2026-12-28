#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include <limits.h>
#include <stddef.h>
#include "common.h"

uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    fseek(fptr_image, 18, SEEK_SET);

    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
   
       if (fseek(fptr, 0, SEEK_END) != 0)
    {
        return -1;
    }

    long size = ftell(fptr);

    if (size < 0)
    {
        return -1;
    }

    rewind(fptr);

    return size;
}


Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    
   char *extn = strrchr(argv[2],'.');
   if((extn == NULL) || strcmp(extn,".bmp") != 0)
   {
	   printf("Invalid input image extension.\n");
	   return e_failure;
   }
   encInfo->src_image_fname = argv[2];
   
    extn = NULL;
    extn = strrchr(argv[3],'.');
    if((extn == NULL) || strcmp(extn,".txt") != 0)
    {
	    printf("Invalid secret file extension.\n");
	    return e_failure;
    }
    encInfo->secret_fname = argv[3];
    strcpy(encInfo->extn_secret_file, extn);

    extn = NULL;
    if (argv[4] == NULL)
    {
    	encInfo->stego_image_fname = "stego.bmp";
    }
    else
    {
    	extn = strrchr(argv[4], '.');

        if (extn == NULL || strcmp(extn, ".bmp") != 0)
        {
        	printf("Invalid output image extension\n");
        	return e_failure;
    	}

    	encInfo->stego_image_fname = argv[4];
    }
   return e_success;
}

Status open_files(EncodeInfo *encInfo)
{
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");

    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
        return e_failure;
    }

    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");

    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
        return e_failure;
    }

    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");

    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        return e_failure;
    }
   
  
   

    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{

    encInfo->image_capacity =
        get_image_size_for_bmp(encInfo->fptr_src_image);

    if (encInfo->image_capacity == 0)
    {
        fprintf(stderr, "Error: Unable to get image capacity\n");
        return e_failure;
    }

    encInfo->size_secret_file =
        get_file_size(encInfo->fptr_secret);

    if (encInfo->size_secret_file < 0)
    {
        fprintf(stderr, "Error: Unable to get secret file size\n");
        return e_failure;
    }

    
    long required_bits = 16 + 32 + (strlen(encInfo->extn_secret_file) * 8) + 32 + (encInfo->size_secret_file * 8);

    if (encInfo->image_capacity >= required_bits)
    {
        return e_success;
    }
    else
    {
        fprintf(stderr, "Error: Image does not have enough capacity\n");
        return e_failure;
    }
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    

    char buffer[54];


    rewind(fptr_src_image);


    if (fread(buffer, 1, 54, fptr_src_image) != 54)
    {
        fprintf(stderr, "Error: Unable to read BMP header\n");
        return e_failure;
    }


    if (fwrite(buffer, 1, 54, fptr_dest_image) != 54)
    {
        fprintf(stderr, "Error: Unable to write BMP header\n");
        return e_failure;
    }

    return e_success;
}


Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    
    char buffer[8];

    for(int i=0;magic_string[i];i++)
    {
	    if(fread(buffer ,1,8,encInfo->fptr_src_image) != 8)
	    {
		    fprintf(stderr, "Error: Unable to read 8 bytes\n");
		    return e_failure;
	    }
	    if(encode_byte_to_lsb(magic_string[i],buffer) != e_success)
	    {
		    return e_failure;
	    }
	    if(fwrite(buffer,1,8,encInfo->fptr_stego_image) != 8)
	    {
		    return e_failure;
	    }
    }
	    return e_success;
}
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    
    char buffer[32];

   
    if(fread(buffer,1,32,encInfo->fptr_src_image) != 32)
    {
          fprintf(stderr, "Error: Unable to read 32 bytes\n");
          return e_failure;
    }
    if(encode_size_to_lsb(size,buffer) != e_success)
    {
          return e_failure;
    }
    if(fwrite(buffer,1,32,encInfo->fptr_stego_image) != 32)
    {
          return e_failure;
    }
    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
   
    char buffer[8];

    for (size_t i = 0; i < strlen(file_extn); i++)
    {
            if(fread(buffer ,1,8,encInfo->fptr_src_image) != 8)
            {
                    fprintf(stderr, "Error: Unable to read 8 bytes\n");
                    return e_failure;
            }
            if(encode_byte_to_lsb(file_extn[i],buffer) != e_success)
            {
                    return e_failure;
            }
            if(fwrite(buffer,1,8,encInfo->fptr_stego_image) != 8)
            {
                    return e_failure;
            }
            
    }
    return e_success;
   
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    
     char buffer[32];

    if (file_size < 0 || file_size > INT_MAX)
    {
        fprintf(stderr, "Invalid secret file size\n");
        return e_failure;
    }

    if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
    {
        fprintf(stderr, "Unable to read image data\n");
        return e_failure;
    }

    if (encode_size_to_lsb((int)file_size, buffer) != e_success)
    {
        return e_failure;
    }

    if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        fprintf(stderr, "Unable to write image data\n");
        return e_failure;
    }

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
     char image_buffer[8];
    char data;

    for (long i = 0; i < encInfo->size_secret_file; i++)
    {
        if (fread(&data, 1, 1, encInfo->fptr_secret) != 1)
        {
            fprintf(stderr, "Unable to read secret file data\n");
            return e_failure;
        }

        if (fread(image_buffer, 1, 8,
                  encInfo->fptr_src_image) != 8)
        {
            fprintf(stderr, "Unable to read image data\n");
            return e_failure;
        }

        if (encode_byte_to_lsb(data, image_buffer) != e_success)
        {
            return e_failure;
        }

        if (fwrite(image_buffer, 1, 8,
                   encInfo->fptr_stego_image) != 8)
        {
            fprintf(stderr, "Unable to write image data\n");
            return e_failure;
        }
    }

    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
   char buffer[1024];
    size_t bytes_read;

    while ((bytes_read = fread(buffer, 1, sizeof(buffer), fptr_src)) > 0)
    {
        if (fwrite(buffer, 1, bytes_read, fptr_dest) != bytes_read)
        {
            fprintf(stderr, "Error: Unable to copy remaining image data\n");
            return e_failure;
        }
    }

    if (ferror(fptr_src))
    {
        fprintf(stderr, "Error: Unable to read source image\n");
        return e_failure;
    }

    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    // logic
    unsigned char secret_byte = (unsigned char) data;
    for(int i=0;i < 8;i++)
    {
	    unsigned char bit = (secret_byte  >> (7 - i)) & 1;

	    image_buffer[i] = (image_buffer[i] & 0xFE)| bit;
    }
    return e_success;

}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
    unsigned int secret_byte = (unsigned int) size;
    for(int i=0;i < 32;i++)
    {
            unsigned int bit = (secret_byte >> (31 - i)) & 1;

            imageBuffer[i] = (imageBuffer[i] & 0xFE) | bit;
    }
    return e_success;

}

Status do_encoding(EncodeInfo *encInfo)
{
    
    if (open_files(encInfo) != e_success)
    {
        fprintf(stderr, "Error: Opening files failed\n");
        return e_failure;
    }

    if (check_capacity(encInfo) != e_success)
    {
        fprintf(stderr, "Error: Image capacity check failed\n");
        return e_failure;
    }

    if (copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image) != e_success)
    {
        fprintf(stderr, "Error: Copying BMP header failed\n");
        return e_failure;
    }
    if (encode_magic_string(MAGIC_STRING, encInfo) != e_success)
    {
        fprintf(stderr, "Error: Encoding magic string failed\n");
        return e_failure;
    }
    if (encode_secret_file_extn_size( strlen(encInfo->extn_secret_file), encInfo) != e_success)
    {
        fprintf(stderr, "Error: Encoding extension size failed\n");
        return e_failure;
    }
    if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) != e_success)
    {
        fprintf(stderr, "Error: Encoding extension failed\n");
        return e_failure;
    }
    if (encode_secret_file_size(encInfo->size_secret_file, encInfo)
            != e_success)
    {
        fprintf(stderr, "Error: Encoding secret file size failed\n");
        return e_failure;
    }
    if (encode_secret_file_data(encInfo) != e_success)
    {
        fprintf(stderr, "Error: Encoding secret file data failed\n");
        return e_failure;
    }
    if (copy_remaining_img_data(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) != e_success)
    {
        fprintf(stderr, "Error: Copying remaining image data failed\n");
        return e_failure;
    }
    return e_success;
}

