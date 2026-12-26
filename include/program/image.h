/** The layout of a program that has been built for the Raspberry Pi */

#ifndef _IMAGE_H_
#define _IMAGE_H_

/** The start of a program's image. src/program/start.S fills it in. All fields are addresses in the program's
 * address space. The parts of the image follow each other, and each starts on a new page */
struct program_image {
    /** Where the image, and with it the code, starts */
    unsigned long start;
    /** The first instruction to run */
    unsigned long entry;
    unsigned long code_end;
    unsigned long constants_end;
    /** The end of the initialized data, which is also the end of what is stored in the image */
    unsigned long data_end;
    /** The end of the data that starts out as zeros */
    unsigned long zeros_end;
};

#endif //_IMAGE_H_
