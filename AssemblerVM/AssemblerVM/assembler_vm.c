// name: Parker Oberg
// AssemblerVM: assembles x86-style assembly into 16-bit machine code
//              and runs it on a simulated CPU
// date: 12/21/2025
//
// i/o files (in programs/, select one with ASM_FILE_NAME below):
//
//		01_split_command.asm
//		02_mov.asm
//		03_add.asm
//		04_store_to_memory.asm
//		05_data_values.asm
//
//		06_jump_equal.asm          06_jump_equal_false.asm
//		06_jump_not_equal.asm      06_jump_not_equal_false.asm
//		06_jump_above.asm          06_jump_above_false.asm
//		06_jump_above_equal.asm    06_jump_above_equal_false.asm
//		06_jump_below.asm          06_jump_below_false.asm
//		06_jump_below_equal.asm    06_jump_below_equal_false.asm
//
//		07_sum_loop.asm
//		08_function_call.asm
//		08_function_call_alt.asm
//		input_sum_loop.asm
//
 // description: Program that simulates an assembler and virtual machine in C
 // compilable files: .asm files
 // files must use only the commands listed below


#define _CRT_SECURE_NO_WARNINGS     // lets us use deprecated code

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <ctype.h>

char ASM_FILE_NAME[ ] = "programs/07_sum_loop.asm";

#define MAX 400			    // strlen of simulators memory can be changed
#define COL 7			       // number of columns for output
#define LINE_SIZE 100	    // For c-strings
#define MAX_ADDRESS 100     // max memory address for infinite loop handeling

//OPERAND TYPES, REGISTERS AND OTHER
#define AXREG 0
#define BXREG 1
#define CXREG 2
#define DXREG 3
#define BXADDR 4
#define BXPLUS 5
#define ADDRESS 6
#define CONSTANT 7

//commands
#define RET 3
#define FUN 4
#define HALT 5
#define GET 6
#define PUT 7
#define JE 8        //jump if equal
#define JNE 9       //jump if not equal
#define JB 10       //jump if below
#define JBE 11      //jump if below or equal
#define JA 12       //jump if above
#define JAE 13      //jump if above or equal
#define JMP 14      //unconditional jump
#define CMP 96
#define SUB 128
#define ADD 160
#define MOVREG 192
#define MOVMEM 224

//boolean
#define TRUE 1
#define FALSE 0

enum operType { reg, mem, constant, arrayBx, arrayBxPlus, none };     //list of all types of operand types

//Registers and flag add the stack pointer
struct Registers
{
	int AX;
	int BX;
	int CX;
	int DX;
	int flag;
	int stackPointer;
}regis;

//GLOBAL VARIABLES
typedef short int Memory;       //sets the type of memory to short int 
Memory memory[MAX] = { 0 };     //global variable the memory of the virtual machine
Memory address;                 //global variable the current address in the virtual machine

//function prototypes
void runMachineCode( );	                                                            // Executes the machine code
void splitCommand( char line[ ], char part1[ ], char part2[ ], char part3[ ] );     // splits line of asm into it's three parts
void convertToMachineCode( FILE *fin );	                                          // Converts a single line of ASM to machine code
void assembler( );			                                                         // Converts the entire ASM file and stores it in memory
void printMemoryDump( );	                                                         // Prints memory with commands represented as integers

// Helper functions prototypes
int convertToNumber( char line[ ], int start );     // converts a sub-string to an int
int whichOperand( char operand[]);			          // Returns the number of the letter register
void changeToLowerCase( char line[ ] );	          // Changes each character to lower case
void printMemoryDumpHex( );				             // Prints memory in hexidecimal
void putValue(int operand, int value);              // puts a value into the correct place based on the operand type
Memory getValue(Memory operand);                    // gets a value from the correct place based on the operand type

int main( )
{
	//printMemoryDump( );     //displays the starting memory, remove once code works
	assembler( );
	printf( "\n" );           //adds space for halt at top of memory
	runMachineCode( );

	printMemoryDump( );       //displays memory with final values

	printf( "\n" );
	system( "pause" );
	return 0;
}

/********************   assembler   ***********************
changes the assembly code to machine code and places the
commands into the memory.
parameters: none
return value: none
-----------------------------------------------------------*/
void assembler( )
{
	address = 0;
	FILE* fin;		// File pointer for reading in the assembly code.

	fopen_s( &fin, ASM_FILE_NAME, "r" );
	if ( fin == NULL )
	{
		printf( "Error, file didn't open\n\nExiting program...\n\n" );
		system( "pause" );
		exit( 1 );
	}
	for (int i = 0; i < MAX && !feof(fin); i++)
	{
		convertToMachineCode( fin );
	}
}

/*********************   splitFunction   ********************
Splits function into its parts
*parameters:
* line - the line of asm to split (similar to splitCommand)
* return value: n/a
----------------------------------------------------------------*/
void splitFunction( char line[ LINE_SIZE ] )
{
	Memory machineCode = 0;                           // initialize needed variables and counters
	int counter = 0;
	int index = 0;
	machineCode = FUN;                                // encode FUNCTION command
	memory[ address ] = machineCode;
	address++;
	machineCode = convertToNumber( line, 4 );         // index 4 will always be the start of the location in memory of the function
	memory[ address ] = machineCode;
	address++;
	index = 4;

	while ( line[ index ] != ' ' )                    // skips the [location] token 
	{
		index++;
	}
	int numParameters = convertToNumber( line, index );      // converts number of parameters
	machineCode = numParameters;                             // encodes numParameters
	memory[ address ] = machineCode;
	address++;
	index++;

	while ( counter != numParameters )                       // begin encoding process of data members of the function
	{
		while ( line[ index ] != ' ' && line[ index ] != '\0' && line[ index ] != '\n' )
		{
			index++;
		}
		while ( line[ index ] == ' ' )                        // skip whitespace
		{
			index++;
		}
		machineCode = convertToNumber( line, index );         // encode next data member
		memory[ address ] = machineCode;
		address++;
		counter++;
		while ( line[ index ] != ' ' && line[ index ] != '\0' && line[ index ] != '\n' )
		{
			index++;       // skip data member token to continue loop
		}
	}
	return;              // end of function asm line
}

/*********************   pop   ********************
Helper function for stack manipulation: removing from stack
*parameters:
* n/a
* return value: int - next value on the stack
----------------------------------------------------------------*/
int pop( )
{
	regis.stackPointer++;
	int value = memory[ regis.stackPointer ];
	return value;
}

/*********************   push   ********************
Helper function for stack manipulation: adding to stack
*parameters:
* int - value to put on the stack
* return value: n/a
----------------------------------------------------------------*/
void push( int value )
{
	memory[ regis.stackPointer ] = value;
	regis.stackPointer--;
}

/********************   convertToMachineCode   ***********************
Converts a single line of ASM to machine code
parameters:
FILE* fin -
 the file pointer to the asm file
 return value: none
---------------------------------------------------------------------*/
void convertToMachineCode( FILE* fin )
{
	char line[ LINE_SIZE ];	      	  // full command
	char part1[ LINE_SIZE ];	        // the asm command
	char part2[ LINE_SIZE ] = "";      // the two operands, could be empty
	char part3[ LINE_SIZE ] = "";
	part3[ 0 ] = '\0';
	Memory machineCode = 0;			     // One line of converted asm code from the file
	Memory operand3 = 0;

	fgets( line, LINE_SIZE, fin );     // Takes one line from the asm file

	if ( line[ 0 ] == '\n' )           //skip blanks, numbers, and comments
	{
		address++;
		return;
	}
	if ( isdigit( line[ 0 ] ) )		  //convert to number and put in memory
	{
		memory[ address ] = convertToNumber( line, 0 );
		address++;
		return;
	}
	if ( line[ 0 ] == ';' )		        //comment line, skip
	{
		return;
	}

	changeToLowerCase( line );

	splitCommand( line, part1, part2, part3 );
	if ( part1[ 0 ] == 'h' )                      //halt
	{
		memory[ address ] = HALT;
		address++;
	}
	else if ( line[ 0 ] == 'f' )
	{
		splitFunction( line );
		address++;
		return;
	}
	else if ( line[ 0 ] == 'r' )
	{
		machineCode = RET;
		memory[ address ] = machineCode;
		address++;
		return;
	}
	else if ( part1[ 0 ] == 'm' )       //move into a register
	{
		if ( part2[ 0 ] == '[' )         //if moving from memory
		{
			machineCode = MOVMEM;         //put the command MOVMEM into the first
			char temp[ LINE_SIZE ];			//swap part2 and part3
			strcpy( temp, part2 );
			strcpy( part2, part3 );
			strcpy( part3, temp );
		}
		else
		machineCode = MOVREG;            //put the command MOVREG into the first
		machineCode = machineCode | whichOperand( part2 ) << 3;     // bitshifts 3 to the left
		operand3 = whichOperand( part3 );
		machineCode = machineCode | operand3;                       //put the second operand 
		memory[ address ] = machineCode;		                        //assign the machine code to memory
		address++;
		if ( operand3 == CONSTANT || operand3 == ADDRESS )          // encodes constant or address value into memory
		{
			memory[ address ] = convertToNumber( part3, 0 );
			address++;
		}
		else if ( operand3 == BXPLUS )
		{
			memory[ address ] = convertToNumber( part3, 4 );         // bypasses "[BX+", encoding the offset
			address++;
		}
	}
	else if ( part1[ 0 ] == 'a' )       //add into a register
	{
		machineCode = ADD;               //put the command ADD into the first
		machineCode = machineCode | whichOperand( part2 ) << 3;    
		operand3 = whichOperand( part3 );
		machineCode = machineCode | operand3;             
		memory[ address ] = machineCode;
		address++;
		if ( operand3 == CONSTANT || operand3 == ADDRESS )       // encodes constant or address value into memory
		{
			memory[ address ] = convertToNumber( part3, 0 );
			address++;
		}
		else if ( operand3 == BXPLUS )
		{
			memory[ address ] = convertToNumber( part3, 4 );       // bypasses "[BX+", encoding the offset
			address++;
		}
	}
	else if ( part1[ 0 ] == 'p' )     //put the command PUT into memory
	{
		memory[ address ] = PUT;       //put the command PUT into the first
		address++;
		if ( operand3 == CONSTANT || operand3 == ADDRESS )       // encodes constant or address value into memory
		{
			memory[ address ] = convertToNumber( part3, 0 );
			address++;
		}
		else if ( operand3 == BXPLUS )
		{
			memory[ address ] = convertToNumber( part3, 4 );       // bypasses "[BX+", encoding the offset
			address++;
		}
	}

	else if ( part1[ 0 ] == 'c' )
	{
		machineCode = CMP;             //put the command CMP into the first
		machineCode = machineCode | whichOperand( part2 ) << 3;
		operand3 = whichOperand( part3 );
		machineCode = machineCode | operand3; 
		memory[ address ] = machineCode;
		address++;
		if ( operand3 == CONSTANT || operand3 == ADDRESS )       // encodes constant or address value into memory
		{
			memory[ address ] = convertToNumber( part3, 0 );
			address++;
		}
		else if ( operand3 == BXPLUS )
		{
			memory[ address ] = convertToNumber( part3, 4 );       // bypasses "[BX+", encoding the offset
			address++;
		}
	}
	if ( part1[ 0 ] == 'g' )   
	{
		memory[ address ] = GET;      //put the command GET into the first
		address++;
	}
	else if ( part1[ 0 ] == 'j' )
	{
		if ( strcmp( part1, "jmp" ) == 0 )
		{
			memory[ address++ ] = JMP;
		}
		else if ( strcmp( part1, "je" ) == 0 )
		{
			memory[ address++ ] = JE;
		}
		else if ( strcmp( part1, "ja" ) == 0 )
		{
			memory[ address++ ] = JA;
		}
		else if ( strcmp( part1, "jb" ) == 0 )
		{
			memory[ address++ ] = JB;
		}
		else if ( strcmp( part1, "jne" ) == 0 )
		{
			memory[ address++ ] = JNE;
		}
		else if ( strcmp( part1, "jae" ) == 0 )
		{
			memory[ address++ ] = JAE;
		}
		else if ( strcmp( part1, "jbe" ) == 0 )
		{
			memory[ address++ ] = JBE;
		}

		      // next word = address to jump to
		memory[ address++ ] = convertToNumber( part2, 0 );
	}

	//output memory, for debugging, comment out when you don't need it. could use printMemoryDumpHex
	//printf("\n");
	//printMemoryDump();
}


/********************   splitCommand   ***********************
* splits a line of asm into it's parts
* parameters:
* char line[] - the full line of asm
* char part1[] - the command
* char part2[] - the first operand
* char part3[] - the second operand
* return value: none
-----------------------------------------------------------*/
void splitCommand( char line[ ], char part1[ ], char part2[ ], char part3[ ] )
{
	int index = 0;      //the character location in the string line
	int index2 = 0;     //character location in new string ie the parts

	        //moves the first set of characters from line into instruction
	while ( line[ index ] != ' ' && line[ index ] != '\0' && line[ index ] != '\n' )
	{
		part1[ index2 ] = line[ index ];
		index++;
		index2++;
	}
	part1[ index2 ] = '\0';				// add the string stopper

	if ( line[ index ] == '\0' )     //no space, command has no other parts
	{
		strcpy( part2, "\0" );
		strcpy( part3, "\0" );
	}
	else
	{
		     // skip the space
		index++;

		     // moves the second set of characters from line into part2
		index2 = 0;
		while ( line[ index ] != ' ' && line[ index ] != '\0' && line[ index ] != '\n' )
		{
			part2[ index2++ ] = line[ index++ ];
		}
		part2[ index2 ] = '\0';

		if ( line[ index ] == '\0' )
		{
			    // nothing left after part2
			strcpy( part3, "" );
		}
		else
		{
			    // skip the space
			index++;

			    // moves the third set of characters from line into part3
			index2 = 0;
			while ( line[ index ] != '\0' && line[ index ] != '\n' )
			{
				part3[ index2++ ] = line[ index++ ];
			}
			part3[ index2 ] = '\0';
		}
	}
	          //for debugging, comment out when you don't need it
	printf( "\nCommand = %s %s %s", part1, part2, part3 );
}

/********************   runMachineCode   ***********************
Executes the machine code that is in memory, the virtual machine
add parameters and return value
parameters: none
-----------------------------------------------------------*/
void runMachineCode()
{
	Memory mask1 = 224;                  //111 00 000
	Memory mask2 = 24;                   //000 11 000
	Memory mask3 = 7;	                   //000 00 111
	Memory part1, part2, part3;          //command, operand1, 
	Memory newAddr;                      //for MOVMEM, the new address to move to
	int value1, value2;                  //the actual values in the registers or constants
	regis.stackPointer = MAX - 1;        //initialize stack pointer
	address = 0;
	Memory fullCommand = memory[address];
	address++;
	while (fullCommand != HALT)
	{
		part1 = fullCommand & mask1;
		part2 = (fullCommand & mask2) >> 3;
		part3 = fullCommand & mask3;
		if (part1 == MOVREG)
		{
			value1 = getValue( part3 );     //get the value from part3, looks at operand, returns value
			putValue( part2, value1 );      // first part is register, second is a value: puts value where part2 says to go
		}
		if (part1 == ADD)
		{
			value1 = getValue(part2);                //retrieve value from given register
			value2 = value1 + getValue(part3);       //add both values together
			putValue(part2, value2);                 //insert new value into given register
		}
		if (fullCommand == PUT)
		{
			printf("\t\t AX is %d\n", regis.AX);     //prints the contents of register AX
		}
		if (part1 == MOVMEM)
		{
			value1 = getValue(part2);        //get the value from part2, looks at operand, returns value
			newAddr = memory[ address ];     //get the address from the next memory location
			address++;
			memory[ newAddr ] = value1;      //put the value into the memory location specified
		}
		if (part1 == CMP)
		{
			value1 = getValue(part2);        //get the value from part2, looks at operand, returns value
			value2 = getValue(part3);        //get the value from part3, looks at operand, returns value
			if ( value1 < value2 )
			{
				regis.flag = -1;              //set flag to less than
			}
			else if ( value1 == value2 )
			{
				regis.flag = 0;               //set flag to equal
			}
			else
			{
				regis.flag = 1;               //set flag to greater than
			}
		}
		if (fullCommand == GET)
		{
			int inputValue;
			printf("GET -> Enter an integer: ");
			scanf_s("%d", &inputValue);     //get user input
			     //store input in AX register
			regis.AX = inputValue;
		}
		else if ( fullCommand == RET )
		{
			int returnValue = regis.AX;       // stores return value of the function (always AX, ignore if fx does not return a value)
			regis.flag = pop( );              // pop off stack in reverse order
			regis.DX = pop( );                // restores values
			regis.CX = pop( );
			regis.BX = pop( );
			regis.AX = pop( );
			int returnAddress = pop( );
			memory[ returnAddress - 1 ] = returnValue;
			address = returnAddress;
		}
		else if ( fullCommand == FUN )
		{
			int functionStartAddress = memory[ address ];       // pulls [location], numParameters, and returnAddress
			int numParametersAddress = address + 1;
			int numParameters = memory[ numParametersAddress ];
			int returnAddress = address + numParameters + 3;
			push( returnAddress );                              // put flag, regs, returnAddress on stack
			push( regis.AX );
			push( regis.BX );
			push( regis.CX );
			push( regis.DX );
			push( regis.flag );
			memory[ functionStartAddress - 1 ] = numParametersAddress;       // sets address of numParameters above function
			address = functionStartAddress;                                  // moves to the function in memory
		}
		      //jump commands
		switch ( fullCommand )
		{
			case JMP:
			{
				Memory target = memory[ address++ ];
				address = target;                   // unconditional jump
				break;
			}

			case JE:
			{
				Memory target = memory[ address++ ];
				if ( regis.flag == 0 )              // jump only on equal
					address = target;
				break;
			}

			case JA:
			{
				Memory target = memory[ address++ ];
				if ( regis.flag > 0 )               // jump if greater
					address = target;
				break;
			}

			case JB:
			{
				Memory target = memory[ address++ ];
				if ( regis.flag < 0 )               // jump if below
					address = target;
				break;
			}

			case JNE:
			{
				Memory target = memory[ address++ ];
				if ( regis.flag != 0 )              // jump if not equal
					address = target;
				break;
			}

			case JAE:
			{
				Memory target = memory[ address++ ];
				if ( regis.flag >= 0 )              // jump if above or equal
					address = target;
				break;
			}

			case JBE:
			{
				Memory target = memory[ address++ ];
				if ( regis.flag <= 0 )              // jump if below or equal
					address = target;
				break;
			}
		}


		     //if address is larger than MAX_ADDRESS, pause and print memory dump (infinite loop handling)
		if (address > MAX_ADDRESS)
		{
			printMemoryDump();
			printf( "INFINITE LOOP!\n" );
			system("pause");
		}

		fullCommand = memory[address];     //the next command
		address++;
		     //debugging, comment out when you don't need it
		printMemoryDump();
	}
}

/*********************************************************************************
/****************************   HELPER FUNCTIONS   *******************************
/*********************************************************************************

/****************************   printMemoryDump   ********************************
prints memory by number
MAX is the amount of elements in the memory array (Vicki used 100)
COL is the number of columns that are to be displayed (Vicki used 7)
parameters: none
return value: none
---------------------------------------------------------------------------------*/
void printMemoryDump( )
{
	int numRows = MAX / COL + 1;     //number of rows that will print
	int carryOver = MAX % COL;		   //number of columns on the bottom row
	int location;                    //the current location being called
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
	printf( "\nAX:%d\t", regis.AX );
	printf( "BX:%d\t", regis.BX );
	printf( "CX:%d\t", regis.CX );
	printf( "DX:%d\n\n", regis.DX );
	printf( "Address: %d\n", address );
	printf( "Flag: %d\n\n", regis.flag );
}


/*********************   printMemoryDumpHex   ********************
Prints memory in
*parameters: none
*return value: none
----------------------------------------------------------------*/
void printMemoryDumpHex( )
{
	int numRows = MAX / COL + 1;     //number of rows that will print
	int carryOver = MAX % COL;       //number of columns on the bottom row
	int location;                    //the current location being called
	for ( int row = 0; row < numRows; row++ )
	{
		location = row;
		for ( int column = 0; location < MAX && column < COL; column++ )
		{
			if ( !( numRows - 1 == row && carryOver - 1 < column ) )
			{
				printf( "%5d.%3x", location, memory[ location ] );
				location += ( numRows - ( carryOver - 1 < column ) );
			}
		}
		printf( "\n" );
	}
	printf( "\nAX:%d\t", regis.AX );
	printf( "BX:%d\t", regis.BX );
	printf( "CX:%d\t", regis.CX );
	printf( "DX:%d\n", regis.DX );
	printf( "Address: %d\n", address );
	printf( "Flag: %d\n\n", regis.flag );
}

/*****************************************************************************/
/*********** helper function for converting to machine code ******************/
/*****************************************************************************/

/*********************   whichOperand   ***************************
* changes the letter of the register to a number 
* parameters:
* letter - the first letter of the operand, register, number, [
* return value - the number of the register
*--------------------------------------------------------------*/
int whichOperand( char operand[ ] )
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
	else if ( isdigit( letter ) || letter == '-' )                       // '-' for negative constants
	{
		return CONSTANT;
	}
	else if ( letter == '[' )
	{
		if ( operand[ 1 ] == 'b' && operand[ 2 ] == 'x' )                 // check for BXADDR or BXPLUS in the base ADDRESS case
		{
			if ( operand[ 3 ] == '+' )
			{
				return BXPLUS;
			}
			else
			{
				return BXADDR;
			}
		}
		return ADDRESS;
	}
	return -1;      //something went wrong if -1 is returned
}

/*********************ConvertToNumber ********************/
/* takes in a line and converts digits to a integer  
/* parameters:
/* line - is the string of assembly code to convert           
/* start - is the location where the line is being converted, 
/*--------------------------------------------------------------*/
int convertToNumber( char line[ ], int start )
{
	int value;             // is the integer value of the digits in the code
	char number[ 16 ];     //just the digits
	int negative = 0;      //negative or positive number

	int i = 0;
	while ( line[ start ] == '[' || line[ start ] == ' ' )
	{
		start++;
	}
	if ( line[ start ] == '-' )
	{
		start++;
		negative = 1;
	}
	while ( i < 16 && isdigit( line[ start ] ) )
	{
		number[ i ] = line[ start ];
		i++;
		start++;
	}
	number[ i ] = '\0';
	value = atoi( number );
	if ( negative == 1 )
	{
		value = -value;
	}
	return value;
}

/*********************   changeToLowerCase   ********************
/* Changes each character to lower case
/* parameters:
/* line - the string that was entered the line is completely changed to lower case
/* return value: none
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


/*********************   putValue   ********************
/* Puts value where it belongs based on the operand type
/* parameters:
/* operand - the type of operand, register or constant
/* value - the value to be placed
/* return value: none
----------------------------------------------------------------*/
void putValue( int operand, int value )
{
	if ( operand == AXREG )
	{
		regis.AX = value;
	}
	else if ( operand == BXREG )
	{
		regis.BX = value;
	}
	else if ( operand == CXREG )
	{
		regis.CX = value;
	}
	else if ( operand == DXREG )
	{
		regis.DX = value;
	}
	else if ( operand == ADDRESS )
	{
		int newAddress = 0;
		newAddress = memory[ address ];
		address++;
		memory[ newAddress ] = value;
	}
	else if ( operand == BXADDR )
	{
		memory[ regis.BX ] = value;
	}
	else if ( operand == BXPLUS )
	{
		int offset = memory[ address ];
		address++;
		memory[ regis.BX + offset ] = value;
	}
}

/*********************   getValue   ********************
/* Gets value of the operand type
/* parameters:
/* operand - the type of operand, register or constant
/* return value: the value of the operand
----------------------------------------------------------------*/
Memory getValue( Memory operand )
{
	int value;
	switch ( operand )       //switches to designated operand to retrieve value
	{
		case AXREG:
			return regis.AX;
			break;
		case BXREG:
			return regis.BX;
			break;
		case CXREG:
			return regis.CX;
			break;
		case DXREG:
			return regis.DX;
			break;
		case CONSTANT:
			value = memory[ address ];
			address++;
			return value;
			break;
		case ADDRESS:         // used for: MOV REG ADDR commands
			value = memory[ address ];
			address++;
			return memory[ value ];
			break;
		case BXADDR:
			return memory[ regis.BX ];
			break;
		case BXPLUS:
			value = memory[ address ];
			address++;
			return memory[ regis.BX + value ];
			break;
	}
	return 0;
}

/*********************   Problems   ********************
/* sum is inaccurate in 08_function_call.asm
----------------------------------------------------------------*/