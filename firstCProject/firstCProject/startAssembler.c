//need to create the functions run the array notation. 
#define _CRT_SECURE_NO_WARNINGS  // lets us use depricated code

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

char ASM_FILE_NAME[ ] = "part1PO.asm";

#define MAX 150			// strlen of simulators memory can be changed
#define COL 7			// number of columns for output
#define LINE_SIZE 20	// For c-strings

//OPERAND TYPES, REGISTERS AND OTHER
#define AXREG 0
#define BXREG 1
#define CXREG 2
#define DXREG 3
#define CONSTANT 7

//commands
#define HALT 5
#define MOVREG 192

//boolean
#define TRUE 1
#define FALSE 0

enum operType { reg, mem, constant, arrayBx, arrayBxPlus, none };  //list of all types of operand types

//Registers and flag add the stack pointer
struct Registers
{
	int AX;
	int BX;
	int CX;
	int DX;
	int flag;
}regis;

//GLOBAL VARIABLES
typedef short int Memory;  //sets the type of memory to short int 
Memory memory[MAX] = { 0 };   //global variable the memory of the virtual machine
Memory address;     //globla variable the current address in the virtual machin

void runMachineCode( );	// Executes the machine code	****NEEDS WORK***
void splitCommand( char line[ ], char command[ ], char part1[ ], char part2[ ] );	// splits line of asm into it's three parts	****NEEDS WORK***
void convertToMachineCode( FILE *fin );	// Converts a single line of ASM to machine code	***NEEDS WORK***
void assembler( );			// Converts the entire ASM file and stores it in memory
void printMemoryDump( );	// Prints memeory with commands represented as integes

// Helper functions.
int convertToNumber( char line[ ], int start );	// converts a sub-string to an int
int whichOperand( char operand[]);			// Returns the number of the letter registar
void changeToLowerCase( char line[ ] );	// Changes each character to lower case
void printMemoryDumpHex( );				// Prints memory in hexedecimal
void putValue( int operand, int value );
Memory getValue( Memory operand );


int main( )
{
	//printMemoryDump( );  //displays the starting memory
	assembler( );
	runMachineCode( );
	printMemoryDumpHex( );  //displays memory with final vaules in hex
	printMemoryDump( );  //displays memory with final vaules
	printf( "\n" );
	system( "pause" );
	return 0;
}

/********************   assembler   ***********************
changes the assembly code to machine code and places the
commands into the memory.
-----------------------------------------------------------*/
void assembler( )
{
	address = 0;
	FILE *fin;		// File pointer for reading in the assembly code.

					//recommend changeing so you can type in file name
	fopen_s( &fin, ASM_FILE_NAME, "r" );
	if ( fin == NULL )
	{
		printf( "Error, file didn't open\n\nExiting program...\n\n" );
		system( "pause" );
		exit( 1 );
	}

	for ( int i = 0; i < MAX && !feof( fin ); i++ )
	{
		convertToMachineCode( fin );

	}
}

/********************   runMachineCode   ***********************
Executes the machine code, the virtual machine

Needs to be written
-----------------------------------------------------------*/
void runMachineCode()
{
	Memory mask1 = 224;   //111 00 000
	Memory mask2 = 24;    //000 11 000
	Memory mask3 = 7;	  //000 00 111
	Memory part1, part2, part3;
	int value1, value2;   //the actual values in the registers or constants
	address = 0;
	Memory command = memory[address];
	address++;
	while (command != HALT)
	{
		part1 = command & mask1;
		part2 = command & mask2;
		part3 = command & mask3;
		if ( part1 == MOVREG )
		{
			//write the code that puts the value in part3 into the register part2
		}
		command = memory[ address ];
		address++;
	}
}

/********************   splitCommand   ***********************
splits line of asm into it's three parts

Needs work, comment must be corrected
-----------------------------------------------------------*/
void splitCommand( char line[ ], char instruction[ ], char part1[ ], char part2[ ] )
{
	char* spacePtr;          //pointer where the first space occures
	int index = 0;           //the character location in the string
	int index2 = 0;          //character location in new string ie instruction or part
	while ( line[ index ] != ' ' && line[index] != '\0')
	{
		instruction[ index2 ] = line[ index ];
		index++;
		index2++;
	}
	instruction[ index2 ]= '\0';				// add the string stopper

	if ( line[index] == '\0' )  //no space, command has no other parts
	{
		part1 = "\0";
		part2 = "\0";
	}
	else
	{
		printf( "\nIndex is: %d", index );  //debugging remove when finished
		if ( index < 1 || index > 3 )
		{
			printf( "\a\a\tnumber not in the range\n" );
			system( "pause" );
			exit( 1 );	// This is temporary. You must find a way to deal with index out of bounds.
		}

		//copy the charcters from line into the two parts
		//part1 = "to be done"; //note write one function that works for both
		//part2 = "to be done";

		strcpy(part1,"cx\0");  //temporary values so there is something to see
		strcpy( part2, "654\0");
	}
	printf( "\nCommand = %s %s %s", instruction, part1, part2 );
}

/********************   convertToMachineCode   ***********************
Converts a single line of ASM to machine code

Needs work, comment must be corrected
---------------------------------------------------------------------*/
void convertToMachineCode( FILE *fin )
{
	char line[LINE_SIZE];		// full command
	char instruction[LINE_SIZE];	// the asm commmand
	char operand1[LINE_SIZE], operand2[LINE_SIZE];	// the two operands, could be empty
	int machineCode = 0;			// One line of converted asm code from the file

	fgets( line, LINE_SIZE, fin );		// Takes one line from the asm file
	changeToLowerCase( line );
	
	splitCommand( line, instruction, operand1, operand2 );

	if ( instruction[0] == 'h' )  //halt
	{
		memory[address] = HALT;
		address++;
	}
	else if ( instruction[0] == 'm' )  //move into a register
	{
		//write the code to convert mov to machine code
	}

	printf( "\n" );
	printMemoryDump( );
}

/****************************   printMemoryDump   ********************************
prints memory by number
MAX is the amount of elements in the memory array (Vicki used 100)
COL is the number of columns that are to be displayed (Vicki used 7; was originally called COLUMNS)
---------------------------------------------------------------------------------*/
void printMemoryDump( )
{
	int numRows = MAX / COL + 1;	//number of rows that will print
	int carryOver = MAX % COL;		//number of columns on the bottom row
	int location;   //the current location being called
	for ( int row = 0; row < numRows; row++ )
	{
		location = row;
			for ( int column = 0; location < MAX&&column < COL; column++ )
		{
			if ( !(numRows - 1 == row&&carryOver - 1 < column) )
			{
				printf( "%5d.%5d", location, memory[location] );
				location += (numRows - (carryOver - 1 < column));
			}
		}
		printf( "\n" );
	}

	printf( "\n" );
	printf( "AX:%d\t", regis.AX );
	printf( "BX:%d\t", regis.BX );
	printf( "CX:%d\t", regis.CX );
	printf( "DX:%d\t", regis.DX );
	printf( "\n\n" );
	printf( "Address: %d\n", address );
	printf( "Flag: %d", regis.flag );

	printf( "\n\n" );
}

//-----------------------------------------------------------------------------
//**************   Helper functions   *****************************************
// may be deleted
//-----------------------------------------------------------------------------

/* ASSEMBLER */
/*********************   whichReg   ***************************
changes the letter of the registar to a number.
* letter - the first letter of the operand, register, number, [
* return value - the number of the register
--------------------------------------------------------------*/
int whichOperand( char operand[LINE_SIZE] )
{
	char letter = operand[ 0 ];
	if ( letter == 'a' )
	{
		return AXREG;
	}
	else if ( letter == 'b' )
	{
		return BXREG;
	}
	else if ( letter == 'c' )
	{
		return CXREG;
	}
	else if ( letter == 'd' )
	{
		return DXREG;
	}
	else if ( isdigit( letter ) )
	{
		return CONSTANT;
	}
	return -1;  //something went wrong if -1 is returned
}

/*********************   changeToLowerCase   ********************
Changes each character to lower case
* line - the string that was entered the line is completely changed to lower case
----------------------------------------------------------------*/
void changeToLowerCase( char line[ ] )
{
	int index = 0;
	while ( index < strlen( line ) )
	{
		line[index] = tolower( line[index] );
		index++;
	}
}

/*********************   printMemoryDumpHex   ********************
Prints memory in hexedecimal
----------------------------------------------------------------*/
void printMemoryDumpHex( )
{
	int numRows = MAX / COL + 1;	//number of rows that will print
	int carryOver = MAX % COL;		//number of columns on the bottom row
	int location;   //the current location being called
	for (int row = 0; row < numRows; row++)
	{
		location = row;
		//print(setw( 3 ) << location << "." << setw( 5 ) << memory[location];
		for (int column = 0; location < MAX && column < COL; column++)
		{
			if (!(numRows - 1 == row && carryOver - 1 < column))
			{
				printf( "%5d.%3x", location, memory[location] );
				location += (numRows - (carryOver - 1 < column));
			}
		}
		printf( "\n" );
	}

	printf( "\n" );
	printf( "AX:%d\t", regis.AX );
	printf( "BX:%d\t", regis.BX );
	printf( "CX:%d\t", regis.CX );
	printf( "DX:%d\t", regis.DX );
	printf( "\n\n" );
	printf( "Address: %d\n", address );
	printf( "Flag: %d", regis.flag );

	printf( "\n\n" );
}