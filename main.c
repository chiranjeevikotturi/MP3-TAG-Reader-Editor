#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int read_and_validate_MP3file(FILE *fptr_mp3, const char *filenmae);
int view_mp3(FILE *fptr_mp3, unsigned int tag_size);
int edit_mp3(FILE *fptr_mp3);

int read_and_verify_MP3file_edit(FILE *fptr_edit);
void edit_frame(FILE *fptr_edit, const char *f_id, const char *new_data, unsigned int TAG_size);
const char* map_command_to_frame(const char *command);

int main(int argc, char*argv[])
{
  
  if((argc>1) && (strcmp(argv[1],"-v")==0))
   {
     const char *filename = argv[2];
     if(strcmp(strchr(filename,'.'),".mp3") != 0)
     {
        printf("file do not have .mp3 extension");
        return 0;
      }

       FILE *fptr_mp3 = fopen(filename,"rb");

     unsigned int tag_size = read_and_validate_MP3file(fptr_mp3, filename);
       
       if(tag_size > 0)
       {
        printf("--------------------------Selected View Details of the MP3 file-------------------------------\n\n");
        printf("--------------------------MP3 Tag Reader and Editor For ID3V2.3-------------------------------\n");
        printf("----------------------------------------------------------------------------------------------\n");
        view_mp3(fptr_mp3,tag_size);
	printf("----------------------------------------------------------------------------------------------\n\n");
 	printf("---------------------------Details Displayed Successfully--------------------------------------\n");
       } 
       else
       {         
         printf("Invalid size.\n");
         fclose(fptr_mp3);
         return 1;
       }
    }
   else if((argc == 5) && (strcmp(argv[1],"-e")==0))
   {
       if((strcmp(argv[2],"-t")==0)||(strcmp(argv[2],"-a") == 0)||(strcmp(argv[2],"-A") == 0)||(strcmp(argv[2],"-y") == 0)||(strcmp(argv[2],"-m") == 0)||(strcmp(argv[2],"-c") == 0))
       {
	 printf("--------------------------Selected Edit Details-----------------------\n");
	 printf("--------Selected Edit Option-------------\n");
	 const char *f_id = map_command_to_frame(argv[2]);
         const char *new_data = argv[3];
         const char *filename1 = argv[4];
         FILE *fptr_edit = fopen(filename1,"rb+");
	  if (!fptr_edit) 
	  {
          perror("Error opening file");
          return 1;
          }
 
         unsigned int TAG_size = read_and_verify_MP3file_edit(fptr_edit);
         if(TAG_size > 0)
         {
	  
           edit_frame(fptr_edit, f_id, new_data, TAG_size);
         }
          fclose(fptr_edit);
       }
       else
       printf("To edit please pass like : ./a.out -e -t/-a/-A/-m/-y/-c changing_text mp3filename\n");
       return 1; 
       
       
   }
   else if((strcmp(argv[1],"--help")==0))
    {
    printf("--------------------------HELP MENU-----------------------\n");
    printf("1. -v -> to view mp3 file contents\n2. -e -> to edit mp3 file contents\n");
    printf("    2.1. -t -> to edit song title\n    2.2. -a -> to edit artist name\n    2.3  -A -> to edit album name\n    2.4  -y -> to edit year\n    2.5  -m -> to edit content\n    2.6  -c -> to edit comment\n\n------------------------------------------------------------------------\n");
    return 1;
    }
   else
   {
     printf("--------------------------------------------\n");
     printf("Errror: ./a.out : INVALID ARGUMENTS\nUSAGE :\nTo view please pass like: ./a.out -v mp3filename\n");
     printf("To edit please pass like : ./a.out -e -t/-a/-A/-m/-y/-c changing_text mp3filename\n");
     printf("To get help pass like : ./a.out --help\n");
     return 1;
   }
return 0;
}
   