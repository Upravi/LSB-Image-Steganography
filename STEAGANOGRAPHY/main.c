#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "decode.h"
OperationType check_operation_type(char *);

int main(int argc, char *argv[])             
{
    if (argc < 4 || argc > 5)
    {
        printf("Invalid number of arguments.\n");
        return 1;
    }
    OperationType op = check_operation_type(argv[1]);
    if(op == e_encode)
    {
	    EncodeInfo encInfo;
	    if (read_and_validate_encode_args(argv, &encInfo) == e_success)
	    {
    		  if (do_encoding(&encInfo) == e_success)
                  {
        		printf("Encoding completed successfully.\n");
                  }
                  else
                  {
        		printf("Encoding failed.\n");
        		return 1;
                  }
	    }
            else
	    {
    		printf("Argument validation failed.\n");
                return 1;
            }
    }
    else if(op == e_decode)
    {
	     DecodeInfo decInfo;
            if (read_and_validate_decode_args(argv, &decInfo) == e_success)
            {
                  if (do_decoding(&decInfo) == e_success)
                  {
                        printf("Decoding completed successfully.\n");
                  }
                  else
                  {
                        printf("Decoding failed.\n");
                        return 1;
                  }
            }
            else
            {
                printf("Argument validation failed.\n");
                return 1;
            }
    }
    else
    {
	    printf("Unsupported operation.\n");
	    return 1;
    }
        
}

OperationType check_operation_type(char *symbol)
{
    if(strcmp(symbol,"-e") == 0)
    {
	    return e_encode;
    }
    
    if(strcmp(symbol,"-d") == 0)
    {
	    return e_decode;
    }

      return e_unsupported;
}

