#include "CuTest.h"
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

static char *readFileIntoBuf(const char *filename, unsigned int *flen)
{
   int rc, fd;
   struct stat statbuf;
   char *buf;

   rc = stat(filename, &statbuf);
   if (rc < 0)
   {
      printf("stat of %s failed\n", filename);
      return NULL;
   }

   /* allocate a buffer 1 byte longer than filesize so we 
    * can ensure a NULL termination character at the end.
    */
   buf = calloc(statbuf.st_size+1, 1);
   if (buf == NULL)
   {
      return NULL;
   }

   fd = open(filename, O_RDONLY);
   if (fd < 0)
   {
      free(buf);
      printf("open of %s failed, rc=%d\n", filename, rc);
      return NULL;
   }

   rc = read(fd, buf, statbuf.st_size);
   if (rc < statbuf.st_size)
   {
      free(buf);
      close(fd);
      printf("read failed, rc=%d\n", rc);
      return NULL;
   }

   close(fd);

   *flen = statbuf.st_size;

   return buf;
}

#define ADVANCE_TO_NEWLINE(p, n) do {while ((*(p)) != '\n') {(p)++; (n)++;} } while (0);
#define SKIP_URL_TAG                  "      <URL>"
#define SKIP_PERIODIC_INFORM_TIME_TAG "      <PeriodicInformTime>"

int CuDiff(const char *filename1, const char *filename2)
{
   char *f1buf, *f2buf;
   char *f1, *f1LineStart;
   char *f2, *f2LineStart;
   unsigned int f1len=0, f2len=0;
   unsigned int f1SkippedLen=0, f2SkippedLen=0;
   unsigned int lineNum=1;
   unsigned int compareFailed = 0;
   

   f1buf = readFileIntoBuf(filename1, &f1len);

   f2buf = readFileIntoBuf(filename2, &f2len);

   if (f1buf == NULL || f2buf == NULL)
   {
      free(f1buf);
      free(f2buf);
      return 1;
   }

   f1 = f1LineStart = f1buf;
   f2 = f2LineStart = f2buf;

   while (compareFailed == 0)
   {
      /*
       * Special case for comparing config files.
       * tr69c writes out a dynamically calculated URL and
       * PeriodicInformTime, so skip over those two lines.
       */
      if (!strncmp(f1, SKIP_URL_TAG, strlen(SKIP_URL_TAG)))
      {
         printf("skip over file1 ManagementServer.URL\n");
         ADVANCE_TO_NEWLINE(f1, f1SkippedLen);
         f1--; /* backup one so we get normal end of line processing. */
      }

      if (!strncmp(f2, SKIP_URL_TAG, strlen(SKIP_URL_TAG)))
      {
         printf("skip over file2 ManagementServer.URL\n");
         ADVANCE_TO_NEWLINE(f2, f2SkippedLen);
         f2--; /* backup one so we get normal end of line processing. */
      }

      if (!strncmp(f1, SKIP_PERIODIC_INFORM_TIME_TAG, strlen(SKIP_PERIODIC_INFORM_TIME_TAG)))
      {
         printf("skip over file1 PeriodicInformTag\n");
         ADVANCE_TO_NEWLINE(f1, f1SkippedLen);
         f1--; /* backup one so we get normal end of line processing. */
      }

      if (!strncmp(f2, SKIP_PERIODIC_INFORM_TIME_TAG, strlen(SKIP_PERIODIC_INFORM_TIME_TAG)))
      {
         printf("skip over file2 PeriodicInformTag\n");
         ADVANCE_TO_NEWLINE(f2, f2SkippedLen);
         f2--; /* backup one so we get normal end of line processing. */
      }


      if (*f1 != *f2)
      {
         compareFailed = 1;

         /* go to end of line for both f1 and f2 */
         while ((*f1) != '\n')
         {
            f1++;
         }
         *f1 = 0;  /* NULL terminate the line */

         while ((*f2) != '\n')
         {
            f2++;
         }
         *f2 = 0;  /* NULL terminate the line */

         break;
      }

      /* advance to next character and check for EOF */
      if ((++f1 >= f1buf + f1len) || (++f2 >= f2buf + f2len))
      {
         /*
          * File lengths may not be the same if the lines we skipped
          * over had different lengths, so compensate for the different
          * line lengths.
          */
         if (f1len + f2SkippedLen != f2len + f1SkippedLen)
         {
            printf("file lengths different (%u + %u) (%u + %u)\n",
                         f1len, f2SkippedLen, f2len, f1SkippedLen);
            compareFailed = 1;
         }

         break;
      }


      if (*f1 == '\n') /* reached end of line */
      {
         f1LineStart = ++f1;
         lineNum++;
      }

      if (*f2 == '\n')  /* reached end of line */
      {
         f2LineStart = ++f2;
      }
         
   }


   if (compareFailed)
   {
      // coverity[string_null] config files are always null terminated, plus we put extra null terminations in the logic
      printf("failure at line %d: ->%s<- ->%s<-\n",
                   lineNum, f1LineStart, f2LineStart);
   }

   free(f1buf);
   free(f2buf);

   return compareFailed;
}

