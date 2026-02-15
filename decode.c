#include <stdio.h>
#include "encode.h"
#include "types.h"
#include <string.h>
#include "common.h"
#include "decode.h"


Status read_and_validate_decode_args(int argc,char *argv[], DecodeInfo *decInfo)
{
    if(argc<4 || argc>5)
    {
        return e_failure;
    }
    if(strstr(argv[2], ".bmp") == NULL)
    {
        printf("Error: Image must contain .bmp\n");
        return e_failure;
    }
    else
    {
        //store the argv[2] into the encInfo -> src_image_fname;
        decInfo->stego_image_fname = argv[2];
    }
    decInfo->secret_fname = argv[3];
    return e_success;
}

Status open_decode_files(DecodeInfo *decInfo)
{
    // Src Image file
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");
    // Do Error handling
    if (decInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);

    	return e_failure;
    }

    // Secret file
    decInfo->fptr_secret = fopen(decInfo->secret_fname, "w");
    // Do Error handling
    if (decInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->secret_fname);

    	return e_failure;
    }
    // No failure return e_success
    return e_success;
}

Status skip_bmp_header(FILE *fptr_stego_image)
{
   if(fseek(fptr_stego_image,54,SEEK_SET)!=0)
   {
        printf("Error: Failed for move to the pixels position\n");
        return e_failure;
   }
   return e_success;
}

Status decode_magic_string(const char *magic_string, DecodeInfo *decInfo)
{
    char magic_buffer[strlen(magic_string)+1];
    if(decode_image_to_data(magic_buffer, strlen(magic_string), decInfo->fptr_stego_image)!=e_success)
    {
        printf("Error: Failed to decoding the magic string\n");
        return e_failure;
    }  
    magic_buffer[strlen(magic_string)]='\0';
    if(strcmp(magic_buffer,magic_string)!=0)
    {
        printf("Error: Magic String not matched\n");
        return e_failure;
    }
    return e_success;
}

Status decode_image_to_data(char *data, int size, FILE *fptr_stego_image)
{
    char buffer[8];
    for(int i=0;i<size;i++)
    {
        if(fread(buffer,8,1,fptr_stego_image)!=1)
        {
            printf("Error: Failed to read and storing into the buffer\n");  
            return e_failure;
        }
        decode_lsb_to_byte(&data[i],buffer);
    }
    return e_success;
}

Status decode_lsb_to_byte(char *data, char *image_buffer)
{
    *data = 0;
    for(int i=0;i<8;i++)
    {
        *data = (*data << 1) | (image_buffer[i] & 0x01);
    }
    return e_success;
}

Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];
    if(fread(buffer,32,1,decInfo->fptr_stego_image)!=1)
    {
        printf("Error: Failed to read and storing into the buffer\n");
        return e_failure;
    }
    decode_size_to_lsb(&decInfo->extn_size, buffer);
    return e_success;
}

Status decode_size_to_lsb(long *data, char *image_buffer)
{
    *data = 0;
    for(int i=0;i<32;i++)
    {
        *data = (*data<<1) | (image_buffer[i] & 0x01);
    }
    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    if(decode_image_to_data(decInfo->extn_secret_file, decInfo->extn_size, decInfo->fptr_stego_image)!=e_success)
    {
        printf("Error: Failed to decoded the secret file extension\n");
        return e_failure;
    }    
    decInfo->extn_secret_file[decInfo->extn_size] = '\0';
    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char buffer[32];
    if(fread(buffer,32,1,decInfo->fptr_stego_image)!=1)
    {
        printf("Error: Files doesn't opened\n");
        return e_failure;
    }   
    decode_size_to_lsb(&decInfo->size_secret_file, buffer);
    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];
    char ch;
    for(int i=0;i<decInfo->size_secret_file;i++)
    {
        if(fread(buffer,8,1,decInfo->fptr_stego_image)!=1)
        {
            printf("Error: Failed to read the image data\n");
            return e_failure;
        }
        decode_lsb_to_byte(&ch, buffer);
        if(fwrite(&ch,1,1,decInfo->fptr_secret)!=1)
        {
            printf("Error: Failed to write the secret data\n");
            return e_failure;
        }
    }
    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    if(open_decode_files(decInfo)==e_success)
    {
        printf("Files opened successfully\n");
    }
    else
    {
        printf("Failed: File doesn't opened");
        return e_failure;
    }
    if(skip_bmp_header(decInfo->fptr_stego_image)==e_success)
    {
        printf("BMP header skipped successfully\n");
    }
    else
    {
        return e_failure;
    }
    printf("Decoding Magic String...\n");
    if(decode_magic_string(MAGIC_STRING, decInfo)==e_success)
    {
        printf("Done: Decode Magic String Successfully\n");
    }
    else
    {
        return e_failure;
    }
    printf("Decoding Secret File Extension Size...\n");
    if(decode_secret_file_extn_size(decInfo)==e_success)
    {
        printf("Done: Decoded Secret File Extension Size\n");
    }
    else
    {
        return e_failure;
    }
    printf("Decoding Secret File Extension...\n");
    if(decode_secret_file_extn(decInfo)==e_success)
    {
        printf("Done: Decoded Secret File Extension\n");
    }
    else
    {
        return e_failure;
    }
    printf("Decoding Secret File Size...\n");
    if(decode_secret_file_size(decInfo)==e_success)
    {
        printf("Done: Decoded Secret File Size\n");
    }
    else
    {
        return e_failure;
    }
    printf("Decoding Secret File Data...\n");
    if(decode_secret_file_data(decInfo)==e_success)
    {
        printf("Done: Decoded Secret File Size\n");
    }
    else
    {
        return e_failure;
    }
}
