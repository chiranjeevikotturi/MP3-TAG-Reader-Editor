#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "macro.h"
#include <ctype.h>

unsigned int big_endian_to_int(unsigned char *bytes) 
{
    return (bytes[0] << 24) | (bytes[1] << 16) | (bytes[2] << 8) | bytes[3];
}


void read_frame(FILE *fptr_mp3, char *frame_id, unsigned char *data, unsigned int *size)
{
       if (fread(frame_id, 1, FRAME_ID_SIZE, fptr_mp3)!= FRAME_ID_SIZE)
       {
         frame_id[0] = '\0';
         *size = 0;
         return;
       }
       frame_id[FRAME_ID_SIZE]='\0';

       unsigned char size_bytes[4];

       if(fread(size_bytes, 1, 4, fptr_mp3)!=4)
        {
	frame_id[0] = '\0';
	*size = 0;
	return ;
	}
	
       *size = big_endian_to_int(size_bytes);
	
	if (fseek(fptr_mp3, 2, SEEK_CUR) != 0) {
        perror("Error skipping frame flags");
        frame_id[0] = '\0';
        *size = 0;
        return;
    }

       if (*size > BUFFER_SIZE - 1) 
       {
        //printf("Frame size exceeds buffer size: %u\n", *size);
        *size = 0;
	frame_id[0] = '\0'; //mark as invalid frame id
        return;
       }
    
       if(fread(data, 1, *size, fptr_mp3)!= *size)
       {
	perror("Error reading frame data");
        frame_id[0] = '\0'; // Mark as invalid frame ID
        *size = 0;
        return;
       }	
       data[*size] = '\0';
}


int read_and_validate_MP3file(FILE *fptr_mp3, const char *filename)
{
   if(fptr_mp3 == NULL)
    { 
     perror("fopen");
     fprintf(stderr, "ERROR: Unable to open the file %s\n",filename);
     return 0;
    } 
    unsigned char header[HEADER_SIZE];
    if (fread(header, 1, HEADER_SIZE, fptr_mp3) != HEADER_SIZE) 
      {
        printf("Error reading ID3v2 header.\n");
        fclose(fptr_mp3);
        return 0;
      }
    if(strncmp((char*)header,"ID3",3)!=0)
     {
 	printf("No ID3 tag found in file.\n");
	fclose(fptr_mp3);
 	return 0;
     }
     unsigned char Version1 = header[3];
     unsigned char Version2 = header[4];
    printf("ID3 Version: 2.%d.%d\n",Version1,Version2);
    if (Version1 != 3) 
     {
       printf("This program supports only ID3v2.3 tags.\n");
       fclose(fptr_mp3);
       return 0;
     }
    unsigned int tag_size = big_endian_to_int(&header[6]);
    printf("ID3v2.3 tag size: %u bytes\n", tag_size);
 
  return tag_size;
}
int view_mp3(FILE *fptr_mp3, unsigned int tag_size)
{ 
    unsigned char buffer[BUFFER_SIZE];
    char frame_id[FRAME_ID_SIZE + 1];
    
    while (ftell(fptr_mp3) < tag_size + HEADER_SIZE) 
    {
        unsigned int frame_size = 0;
        read_frame(fptr_mp3, frame_id, buffer, &frame_size);
	//validate frame ID and size

 	if(frame_id[0] == '\0' || frame_size == 0|| frame_size > BUFFER_SIZE -1) 
	{
          //printf("Padding or invlaid frame detected. Stopping read.\n");
           // Scan for the next potential frame ID
            while (ftell(fptr_mp3) < tag_size + HEADER_SIZE) 
		{
                // Read the next possible frame ID
                if (fread(frame_id, 1, FRAME_ID_SIZE, fptr_mp3) != FRAME_ID_SIZE) 
		  {
                    printf("End of tag reached.\n");
                    return 0;
                  }

                // Check if it's a valid frame ID (alphanumeric, 4 characters)
                if (isalnum(frame_id[0]) && isalnum(frame_id[1]) &&
                    isalnum(frame_id[2]) && isalnum(frame_id[3]))
		{
                    fseek(fptr_mp3, -FRAME_ID_SIZE, SEEK_CUR);
                    break;
                }
		    fseek(fptr_mp3, -3, SEEK_CUR);
            }
            continue;
	}

	if (frame_size > tag_size + HEADER_SIZE - ftell(fptr_mp3)) {
            printf("Invalid frame size: %u exceeds remaining tag size.\n", frame_size);
            break;
        }

        //printf("Frame ID: %s, Frame Size: %u\n", frame_id, frame_size);

        if (strcmp(frame_id, "TIT2") == 0) 
        {
            printf("Title         :             %s\n", buffer + 1); // Skip the encoding byte
        } 
        else if (strcmp(frame_id, "TPE1") == 0) 
        {
            printf("Artist        :             %s\n", buffer + 1);
        } 
        else if (strcmp(frame_id, "TALB") == 0) 
        {
            printf("Album         :             %s\n", buffer + 1);
        }
        else if (strcmp(frame_id, "TYER") == 0)
        {
            printf("YEAR          :             %s\n", buffer + 1);
        }
        else if (strcmp(frame_id, "TCON") == 0)
        {
            printf("Music         :             %s\n", buffer + 1);
        }
        else if (strcmp(frame_id, "COMM") == 0)
        {
            printf("Comment       :             %s\n", buffer + 1);
        }
        else 
        {   
  	      
              //Skip unknown frames
              if(fseek(fptr_mp3, frame_size, SEEK_CUR)!=0)
	      {
               perror("Error skipping unknown frame.\n");
               break;
 	      }
        }
    }

    fclose(fptr_mp3); 
    return 0;
}