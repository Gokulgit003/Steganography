/*
   Name: GOKULAKRISHNAN G S
   Date of Submission: 15/01/2026
   Project Title: Steganography using LSB
   Description: This project implements image steganography using the Least Significant Bit (LSB)
                technique in the C programming language. The goal is to securely hide a secret file
                inside a BMP image encode and decode it to extract the secret messages.
                    
                    ---For Encoding---

   Sample input: ./a.out -e beautiful.bmp secret.txt
   Sample output: Do Encoding Procedure
                  Files opened successfully
                  Checking Capacity for beautiful.bmp
                  width = 1024
                  height = 768
                  Done
                  Successfully copied the header of the image
                  Encoding Magic String...
                  Done: Encode Magic String Successfully
                  Encoding Secret File Extension Size...
                  Done: Encoded Secret File Extension Size
                  Encoding Secret File Extension...
                  Done: Encoded Secret File Extension
                  Encoding Secret File Size...
                  Done: Encoded Secret File Size
                  Encoding Secret File Data...
                  Done: Encoded Secret File Size
                  Copying remaining data...
                  Done: Copyied remaining data
                  Encoding Procedure Successfully Completed

                    ---For Decoding---

    Sample Input: ./a.out -d stego.bmp
    Sample Output: Do Decoding Procedure
                   Files opened successfully
                   BMP header skipped successfully
                   Decoding Magic String...
                   Done: Decode Magic String Successfully
                   Decoding Secret File Extension Size...
                   Done: Decoded Secret File Extension Size
                   Decoding Secret File Extension...
                   Done: Decoded Secret File Extension
                   Decoding Secret File Size...
                   Done: Decoded Secret File Size
                   Decoding Secret File Data...
                   Done: Decoded Secret File Size
                   Decoding Procedure Successfully Completed
*/

#include <stdio.h>
#include "encode.h"
#include "types.h"
#include <string.h>
#include "decode.h"

OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1], "-e") == 0)
    {
        return e_encode;
    }
    else if(strcmp(argv[1], "-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}

int main(int argc, char* argv[])
{
    EncodeInfo encInfo;
    DecodeInfo decInfo;
    OperationType res=check_operation_type(argv);
    if(res==e_encode)
    {
        if(read_and_validate_encode_args(argc,argv,&encInfo) == e_success)
        {
            //print the success message
            printf("Do Encoding Procedure\n");
            do_encoding(&encInfo);
            printf("Encoding Procedure Successfully Completed\n");

        }
        else
        {
            //print the failure message
            return e_failure;
        }
    }
    else if(res==e_decode)
    {
        if(read_and_validate_decode_args(argc,argv,&decInfo) == e_success)
        {
            //print the success message
            printf("Do Decoding Procedure\n");
            do_decoding(&decInfo);
            printf("Decoding Procedure Successfully Completed\n");
        }
        else
        {
            //print the failure message
            return e_failure;
        }
    }
    return 0;
}
