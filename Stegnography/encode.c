#include <stdio.h>
#include "encode.h"
#include "types.h"
#include "common.h"
#include <string.h>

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
    //printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    //printf("height = %u\n", height);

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
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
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

/* Check operation type */
OperationType check_operation_type(char *argv[]){
        if(strcmp(argv[1], "-e") == 0){
                return e_encode;
        }else if(strcmp(argv[1], "-d") == 0){
                return e_decode;
        }else{
                return e_unsupported;
        }
}

/* Read and validate Encode args from argv */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo){
	//check whether its not NULL and '.bmp' or not argv[2]
	if(argv[2] != NULL && strstr(argv[2], ".bmp") != NULL){
		encInfo->src_image_fname = argv[2];
	}else{
		return e_failure;
	}

	//check whether its not NULL and '.txt' or not argv[3]
	if(argv[3] != NULL && strstr(argv[3], ".txt") != NULL){
		encInfo->secret_fname = argv[3];
	}else{
		return e_failure;
	}

	//check the last argument is passed or not
	if(argv[4] == NULL){
		encInfo->stego_image_fname = "stego.bmp";
	}else{
		encInfo->stego_image_fname = argv[4];
	}

	return e_success;
}

//get file size
uint get_file_size(FILE *secret){
	fseek(secret, 0, SEEK_END);  //shifting the offset to the end
	return ftell(secret);			     
}

/* check capacity */
Status check_capacity(EncodeInfo *encInfo){
	encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image); //beautiful.bmp size
	encInfo->size_secret_file = get_file_size(encInfo->fptr_secret); //secret file size
	if(encInfo->image_capacity > (54+16+32+32+32+(encInfo->size_secret_file*8))){
		return e_success;
	}else{
		return e_failure;
	}		
									
}

/* Copy bmp image header */
Status copy_bmp_header(FILE *src, FILE *output){
	//copy first 54 bytes
	char str[54];
	rewind(src); //setting the offset to 0
	fread(str, sizeof(char), 54, src);
	fwrite(str, sizeof(char), 54,output);
	return e_success;
}

/* Encode a byte into LSB of image data array */
Status encode_byte_to_lsb(char data, char *image_buffer){
	//data = '#'-> 8 bits
	//image_data -> 8 bytes
	unsigned char mask = 1<<7;

	for(int i = 0; i<8; i++){
		image_buffer[i] = ((image_buffer[i] & 0xFE) | ((data & mask) >> (7-i)));
		mask = mask>>1;
	}

	return e_success;
}

/* Encode function, which does the real encoding */
Status encode_data_to_image(const char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image, EncodeInfo *encInfo){

	/* data = '#*' size = 2 sourceImage = beautiful.bmp destination = stego.bmp
	 * data = '.txt' size = 4 sourceImage = beautiful.bmp destination = stego.bmp*/

	for(int i = 0; i<size; i++){
		fread(encInfo->image_data, 8, sizeof(char), encInfo->fptr_src_image);
		encode_byte_to_lsb(data[i], encInfo->image_data);
		fwrite(encInfo->image_data, 8, sizeof(char), encInfo->fptr_stego_image);
	}

	return e_success;
}

/* Store Magic String */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo){
	encode_data_to_image(magic_string, strlen(magic_string), encInfo->fptr_src_image, encInfo->fptr_stego_image, encInfo);
	return e_success;
}

/*encode size of the secret text extension to the lsb*/
Status encode_size_to_lsb(char *image_buffer, int size){
	unsigned int mask = 1<<31;
	for(int i = 0; i<32; i++){
		image_buffer[i] = ((image_buffer[i]&0xFE) | ((size&mask) >> (31-i)));
		mask = mask>>1;
	}

	return e_success;
}

/*encode size of the secret text extension*/
Status encode_size(int size, FILE *src_image, FILE *stego_image){
	//size = 4
	char str[32];
	fread(str, 32, sizeof(char), src_image);
	encode_size_to_lsb(str, size);
	fwrite(str, 32, sizeof(char), stego_image);
	
	return e_success;
}

/* Encode secret file extenstion */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo){
	file_extn = ".txt";  //secret.txt
	encode_data_to_image(file_extn, strlen(file_extn), encInfo->fptr_src_image, encInfo->fptr_stego_image, encInfo);
	return e_success;
}

/* Encode secret file size */
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo){
	char str[32];   //secret file size = 25 bytes
	fread(str, 32, sizeof(char), encInfo->fptr_src_image);
	encode_size_to_lsb(str, file_size);
	fwrite(str, 32, sizeof(char), encInfo->fptr_stego_image);
	return e_success;
}

/* Encode secret file data*/
Status encode_secret_file_data(EncodeInfo *encInfo){
	char ch;
	fseek(encInfo->fptr_secret, 0, SEEK_SET);

	for(int i = 0; i<encInfo->size_secret_file; i++){
		fread(encInfo->image_data, 8, sizeof(char), encInfo->fptr_src_image);
		fread(&ch, 1, sizeof(char), encInfo->fptr_secret);
		encode_byte_to_lsb(ch, encInfo->image_data);
		fwrite(encInfo->image_data, 8, sizeof(char), encInfo->fptr_stego_image);
	}
	return e_success;
}

/* Copy remaining image bytes from src to stego image after encoding */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest){
	char ch;
	while(fread(&ch, 1, sizeof(char), fptr_src) > 0){
		fwrite(&ch, 1, sizeof(char), fptr_dest);
	}
	return e_success;
}

/* Perform the encoding */
Status do_encoding(EncodeInfo *encInfo){
	if(open_files(encInfo) == e_success){
		printf("INFO:	Opened %s\n", encInfo->src_image_fname);
		printf("INFO:	Opened %s\n", encInfo->secret_fname);
		printf("INFO:	Done\n");

		encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
		fseek(encInfo->fptr_secret, 0, SEEK_SET);

		printf("## Encoding Procedure Started ##\n");

		//check capacity
		printf("Checking for %s size\n", encInfo->secret_fname);
		if(encInfo->size_secret_file == 0){
			printf("INFO:	Done.	Empty\n");
			return e_failure;
		}
		printf("INFO:	Done.	Not Empty\n");
		if(check_capacity(encInfo) == e_success){
			printf("INFO: 	Done.	Found Ok.\n");

			//header copy validation
			printf("INFO:	Copying Image Header\n");
			if(copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image)==e_success){
				printf("INFO:	Done\n");

				//validating encode string
				printf("INFO:	Encoding Magic String Signature\n");
				if(encode_magic_string(MAGIC_STRING, encInfo )== e_success){
					printf("INFO:	Done\n");
					
					//check whether the secret file extension size is successfully encoded or not
					printf("INFO:	Encoding %s File Extension Size\n", encInfo->secret_fname);
                                        if(encode_size(strlen(".txt"),encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success){
                                                 printf("INFO:	Done\n");

						 //After successful encoding of secret file extension size, encode secret file extension
						 printf("INFO:	Encoding %s File Extension\n", encInfo->secret_fname);
						 if(encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_success){
							 printf("INFO:	Done\n");

							 //After successful encoding of secret file extension, encode secret file size
							 printf("INFO:	Encoding %s File Size\n", encInfo->secret_fname);
                                                          if(encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_success){
                                                                  printf("INFO:	Done\n");

								  //encode secret file data
								  printf("INFO:	Encoding %s File Data\n", encInfo->secret_fname);
								  if(encode_secret_file_data(encInfo) == e_success){
									  printf("INFO:	Done\n");

									  //After the seccessfull encoding of secret file, copy remaining data to stego.bmp
									  printf("INFO:	Copying leftover data\n");
									  if(copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success){
										  printf("INFO:	Done\n");
									  }else{
										  printf("INFO:::Remaining data not copied\n");
										  return e_failure;
									  }


								  }else{
									  printf("INFO:::Secret file data not encoded successfully\n");
									  return e_failure;
								  }

                                                          }
                                                          else{
                                                                  printf("INFO:::Secret file size not encoded successfully\n");
                                                                  return e_failure;
                                                          }
					}else{
							 printf("INFO:::Secret file extension not encoded successfully\n");
							 return e_failure;
						 }
                                        }else{
                                                 printf("INFO:::Extension size didnot get encoded\n");
                                                 return e_failure;
                                        }

				}else{
					printf("Magic string not encoded\n");
					return e_failure;
				}

			}else{
				printf("INFO:::Header not copied\n");
			}

		}else{
			printf("Image doesn't have that much capacity\n");
		}

	}else{
		printf("INFO:::File not opened Successfully\n");
		return e_failure;
	}

	return e_success;
}
