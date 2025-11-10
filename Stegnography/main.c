#include <stdio.h>
#include "encode.h"
#include "types.h"

int main(int argc, char *argv[])
{
	
	if(argv[1] != NULL && check_operation_type(argv) == e_encode){
		if(argv[4] == NULL){
			printf("Output file not mentioned. Creating steged_img.bmp as default\n");
		}
		//printf("INFO:   ## Encoding Procedure Started ##\n");
		EncodeInfo encInfo; //struct var created
		if(read_and_validate_encode_args(argv, &encInfo) == e_success){
			printf("INFO:	Opening required files\n");

			//start encoding
			if(do_encoding(&encInfo) == e_success){
				printf("INFO:	## Encoding Done Successfully ##\n");
			}else{
				printf("INFO:	## Encoding Not Done Successfully ##\n");
			}

		}else{
			printf("INFO:::Read and validate NOT SUCCESSFUL\n");
		}
	}else if(argv[1] != NULL && check_operation_type(argv) == e_decode){
		printf("INFO:	## Decoding Procedure Started ##\n");
	}else{
		printf("INFO:::Invalid Output\n");
	}

    return 0;
}
