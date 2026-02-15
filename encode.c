#include <stdio.h>
#include "encode.h"
#include "types.h"
#include <string.h>
#include "common.h"
/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

    	return e_failure;
    }

    // No failure return e_success
    return e_success;
}


Status read_and_validate_encode_args(int argc,char *argv[], EncodeInfo *encInfo)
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
        encInfo->src_image_fname = argv[2];
    }
    if(strchr(argv[3], '.') == NULL)
    {
        printf("Error: Secret file must contain . extension\n");
        return e_failure;
    }
    else
    {
        //store the argv[3] into the encInfo -> secret_fname;
        encInfo->secret_fname = argv[3];
    }
    if(argv[4]!=NULL)
    {
        if(strstr(argv[4], ".bmp") == NULL)
        {
            printf("Error: Output image should contain .bmp\n");
            return e_failure;
        }
        else
        {
            //store the argv[4] into the encInfo -> stego_image_fname
            encInfo->stego_image_fname = argv[4];
        }
    }
    else
    {
        //store the "Stego.bmp"(default name) into the encInfo -> stego_image_fname;
        encInfo->stego_image_fname = "stego.bmp";
    }
    return e_success;
    
        
}

Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
    return e_success;
}
uint get_file_size(FILE *fptr)
{
    fseek(fptr,0,SEEK_END);
    int pos = ftell(fptr);
    rewind(fptr);
    return pos;
}
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char buffer[54];
    rewind(fptr_src_image);
    if(fread(buffer,54,1,fptr_src_image)!=1)
    {
            printf("Error: Failed to read and storing into the buffer\n");
            return e_failure;
    }
    if(fwrite(buffer,54,1,fptr_dest_image)!=1)
    {
            printf("Error: Failed to write and storing into the buffer\n");
            return e_failure;
    }
    return e_success;
}
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    if(encode_data_to_image(magic_string, strlen(magic_string), encInfo->fptr_src_image, encInfo->fptr_stego_image)!=e_success)
    {
        return e_failure;
    }  
    return e_success;
}
Status encode_data_to_image(const char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image)
{
    char buffer[8];
    for(int i=0;i<size;i++)
    {
        if(fread(buffer,8,1,fptr_src_image)!=1)
        {
            printf("Error: Failed to read and storing into the buffer\n");  
            return e_failure;
        }
        encode_byte_to_lsb(data[i],buffer);
        if(fwrite(buffer,8,1,fptr_stego_image)!=1)
        {
            printf("Error: Failed to write and storing into the buffer\n");
            return e_failure;
        }
    }
    return e_success;
}
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    int j=7;
    for(int i=0;i<8;i++)
    {
        int msb=(data>>j)&0x01;
        j--;
        image_buffer[i]=(image_buffer[i] & ~0x01) | msb;
    }
    return e_success;
}
Status encode_secret_file_extn_size(long extn_file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    if(fread(buffer,32,1,encInfo->fptr_src_image)!=1)
    {
        printf("Error: Failed to read and storing into the buffer\n");
        return e_failure;
    }
    encode_size_to_lsb(extn_file_size,buffer);
    if(fwrite(buffer,32,1,encInfo->fptr_stego_image)!=1)
    {
        printf("Error: Failed to write and storing into the buffer\n");
        return e_failure;
    }
    return e_success;
}
Status encode_size_to_lsb(int data, char *image_buffer)
{
    int i,j=31;
    for(i=0;i<32;i++)
    {
        int msb = (data>>j)&1;
        j--;
        image_buffer[i]=(image_buffer[i] & ~0x01) | msb;
    }
    return e_success;
}
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    if(encode_data_to_image(file_extn, strlen(file_extn), encInfo->fptr_src_image, encInfo->fptr_stego_image)!=e_success)
    {
        return e_failure;
    }    
    return e_success;
}
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    if(fread(buffer,32,1,encInfo->fptr_src_image)!=1)
    {
        printf("Error: Files doesn't opened\n");
        return e_failure;
    }   
    encode_size_to_lsb(file_size, buffer);
    if(fwrite(buffer,32,1,encInfo->fptr_stego_image)!=1)
    {
        printf("Error: Files doesn't opened\n");
        return e_failure;
    } 
    return e_success;
}
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char buffer[encInfo->size_secret_file];
    if(fread(buffer,1,encInfo->size_secret_file,encInfo->fptr_secret)!=encInfo->size_secret_file)
    {
        printf("Error: Files doesn't opened\n");
        return e_failure;
    }
    if(encode_data_to_image(buffer,encInfo->size_secret_file,encInfo->fptr_src_image,encInfo->fptr_stego_image)!=e_success)
    {
        printf("Error: Failed in converting to image\n");
        return e_failure;
    }
    return e_success;
}
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char buffer;
    while(fread(&buffer,1,1,fptr_src)==1)
    {
        fwrite(&buffer,1,1,fptr_dest);
    }
    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    if(open_files(encInfo)==e_success)
    {
        printf("Files opened successfully\n");
    }
    else
    {
        printf("Failed: File doesn't opened");
        return e_failure;
    }
    printf("Checking Capacity for beautiful.bmp\n");
    if(check_capacity(encInfo)==e_success)
    {
        printf("Done\n");
    }
    if(copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image)==e_success)
    {
        printf("Successfully copied the header of the image\n");
    }
    else
    {
        return e_failure;
    }
    printf("Encoding Magic String...\n");
    if(encode_magic_string(MAGIC_STRING, encInfo)==e_success)
    {
        printf("Done: Encode Magic String Successfully\n");
    }
    else
    {
        return e_failure;
    }
    printf("Encoding Secret File Extension Size...\n");
    if(encode_secret_file_extn_size(strlen(encInfo->extn_secret_file), encInfo)==e_success)
    {
        printf("Done: Encoded Secret File Extension Size\n");
    }
    else
    {
        return e_failure;
    }
    printf("Encoding Secret File Extension...\n");
    if(encode_secret_file_extn(encInfo->extn_secret_file, encInfo)==e_success)
    {
        printf("Done: Encoded Secret File Extension\n");
    }
    else
    {
        return e_failure;
    }
    printf("Encoding Secret File Size...\n");
    if(encode_secret_file_size(encInfo->size_secret_file, encInfo)==e_success)
    {
        printf("Done: Encoded Secret File Size\n");
    }
    else
    {
        return e_failure;
    }
    printf("Encoding Secret File Data...\n");
    if(encode_secret_file_data(encInfo)==e_success)
    {
        printf("Done: Encoded Secret File Size\n");
    }
    else
    {
        return e_failure;
    }
    printf("Copying remaining data...\n");
    if(copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image)==e_success)
    {
        printf("Done: Copyied remaining data\n");
    }
    else
    {
        return e_failure;
    }
    return e_success;

}







