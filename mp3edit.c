#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "macro.h"

unsigned int big_end_to_int_edit(unsigned char *bytes) 
{
    return (bytes[0] << 24) | (bytes[1] << 16) | (bytes[2] << 8) | bytes[3];
}


void int_to_big_endian(unsigned int value, unsigned char *bytes) {
    bytes[0] = (value >> 24) & 0xFF;
    bytes[1] = (value >> 16) & 0xFF;
    bytes[2] = (value >> 8) & 0xFF;
    bytes[3] = value & 0xFF;
}


const char* map_command_to_frame(const char *command) 
{
    if (strcmp(command, "-t") == 0)
        {
         printf("-----CHANGE THE TITLE--------\n");
         return "TIT2"; // Title
        }
    if (strcmp(command, "-a") == 0)
       {
	printf("-----CHANGE THE ARTIST--------\n"); 
        return "TPE1"; // Artist
       }
    if (strcmp(command, "-A") == 0)
	{
	 printf("-----CHANGE THE ALBUM--------\n"); 
        return "TALB"; // Album
	}
    if (strcmp(command, "-y") == 0)
       {
        printf("-----CHANGE THE YEAR--------\n"); 
        return "TYER"; // Year
	}
    if (strcmp(command, "-m") == 0) 
	{
	  printf("-----CHANGE THE MUSIC--------\n");
          return "TCON"; // Genre
	}
    if (strcmp(command, "-c") == 0)
	{
	 printf("-----CHANGE THE COMMENT--------\n");
         return "COMM"; // Comment
    	}
    return NULL;
}


int read_and_verify_MP3file_edit(FILE *fptr_edit) 
{
    unsigned char header1[HEADER_SIZE];
    if (fread(header1, 1, HEADER_SIZE, fptr_edit) != HEADER_SIZE) 
      {
        printf("Error reading ID3v2 header.\n");
        return 0;
      }

    if (strncmp((char *)header1, "ID3", 3) != 0) 
     {
        printf("No ID3 tag found in file.\n");
        return 0;
     }

    unsigned char version = header1[3];
    if (version != 3) 
     {
        printf("This program supports only ID3v2.3 tags.\n");
        return 0;
     }

    unsigned int TAG_size = big_end_to_int_edit(&header1[6]);
    return TAG_size;
}


void edit_frame(FILE *fptr_edit, const char *f_id, const char *new_data, unsigned int TAG_size) {
    fseek(fptr_edit, HEADER_SIZE, SEEK_SET); // Skip the header

    char current_frame_id[FRAME_ID_SIZE + 1];
    unsigned char f_size_bytes[4];
    unsigned int f_size;
    long frame_start_pos;

    while (ftell(fptr_edit) < TAG_size + HEADER_SIZE) {
        frame_start_pos = ftell(fptr_edit);
        if(fread(current_frame_id, 1, FRAME_ID_SIZE, fptr_edit)!=FRAME_ID_SIZE){
           printf("Error reading frame ID.\n");
           return ;
	  }
        current_frame_id[FRAME_ID_SIZE] = '\0';

        if(fread(f_size_bytes, 1, 4, fptr_edit)!=4)
        {
	  printf("Error reading frame size.\n");
	  return;
	}
        f_size = big_end_to_int_edit(f_size_bytes);

        
 	if (f_size > TAG_size - HEADER_SIZE || f_size == 0) 
	{
            printf("Invalid frame size: %u. Skipping frame.\n", f_size);
            if(fseek(fptr_edit, f_size + 2, SEEK_CUR)!=0){
  	    perror("Error skipping invalid frame");
                break;
            }
            continue;
        }
        if (strcmp(current_frame_id, f_id) == 0) {
            // Found the frame to edit
		unsigned char flags[2];
            if (fread(flags, 1, 2, fptr_edit) != 2) {
                printf("Error reading frame flags.\n");
                return;
            }
            unsigned int new_size = strlen(new_data) + 1;
	    if (new_size > f_size) 
             {
                printf("Expanding frame size from %u to %u bytes.\n",f_size,new_size);

		unsigned int new_tag_size = TAG_size + (new_size - f_size);
                
                 // Update the tag size in the header
                fseek(fptr_edit, 6, SEEK_SET);
                unsigned char tag_size_bytes[4];
                int_to_big_endian(new_tag_size, tag_size_bytes);
                fwrite(tag_size_bytes, 1, 4, fptr_edit);
		fseek(fptr_edit, frame_start_pos, SEEK_SET);
             }
            fseek(fptr_edit, frame_start_pos, SEEK_SET);

            fwrite(f_id, 1, FRAME_ID_SIZE, fptr_edit);
            int_to_big_endian(new_size, f_size_bytes);
            fwrite(f_size_bytes, 1, 4, fptr_edit);

            fwrite(flags, 1, 2, fptr_edit);

            fputc(0, fptr_edit); // Encoding byte
            fwrite(new_data, 1, new_size - 1, fptr_edit);
            
	    for (unsigned int i = new_size; i < f_size; i++) {
                fputc(0, fptr_edit);
            }
	    if(strcmp(f_id,"TYER")==0){
            printf("YEAR	:%s\n\n",new_data);
            printf("-------YEAR SUCCESSFULLY CHANGED------\n");
	    }
	    if(strcmp(f_id,"TIT2") == 0){
            printf("Title	:%s\n\n",new_data);
            printf("-------TITLE SUCCESSFULLY CHANGED------\n");
	    }
	    if(strcmp(f_id,"TPE1") == 0){
            printf("Artist	:%s\n\n",new_data);
            printf("-------ARTIST SUCCESSFULLY CHANGED------\n");
	    }
	    if(strcmp(f_id,"TCON") == 0){
            printf("Music	:%s\n\n",new_data);
            printf("-------MUSIC SUCCESSFULLY CHANGED------\n");
	    }
            if(strcmp(f_id,"COMM") == 0){
            printf("Music	:%s\n\n",new_data);
            printf("-------COMMENT SUCCESSFULLY CHANGED------\n");
	    }
 	    if(strcmp(f_id,"TALB") == 0){
            printf("Album	:%s\n\n",new_data);
            printf("------- ALBUM SUCCESSFULLY CHANGED------\n");
	    }
            return;
        } else 
         {
            // Skip over the current frame data
            fseek(fptr_edit, f_size + 2, SEEK_CUR);
         }
    }

    printf("Frame %s not found.\n", f_id);
}
