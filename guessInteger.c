/*******************************************************************************
Task Description: 
    Write a program called "guessInteger.c" that will play a simple two-player 
    number-guessing game as follows: 
    1.	The program will output "Player 1, enter a number between 1 and 1000:"". 
        If the player enters a number that is not in this range (inclusive), 
        the program will output "That number is out of range."" This repeats until 
        Player 1 has entered a number that is in range. 
    2.	Player 2 (who has not been watching Player 1) has 10 rounds in which to 
        correctly identify the number. At the start of each round, the program 
        will output "Player 2, you have n guess(es) remaining." where n is the 
        number of rounds left
    3.	The program will output "Enter your guess:" and wait for Player 2 to enter 
        a number. 
        a.	If Player 2's guess is too high, the program will output "Too high." 
        b.	If Player 2's guess is too low, the program will output "Too low." 
        c.	If Player 2's guess is correct, the program will output "Player 2 wins." 
            and stop. 
        d.	If Player 2's guess is out of range, the program will output "That number 
            is out of range." and return to Step 3. The number of guesses should not 
            be incremented. 
    4.	If Player 2 has not guessed the number at the end of the 10th round, the 
        program will output "Player 1 wins." and stop. 

    Some sample output is shown over the page, with the user input shown in red:
        Player 1, enter a number between 1 and 1000:
        1500
        That number is out of range.
        Player 1, enter a number between 1 and 1000:
        500
        Player 2, you have 10 guesses remaining.
        Enter your guess:
        750
        Too high.
        Player 2, you have 9 guesses remaining.
        Enter your guess:
        250
        Too low.
        Player 2, you have 8 guesses remaining.
        Enter your guess:
        500
        Player 2 wins.

Note: 
    .	Use macros (#define) to represent all constants, so that it is easy to 
        change things like    the number of guesses allowed, the highest number 
        allowed, and so on. 
    .	Don't use sys.argv[] for user inputs. 
        Use other functions such as scanf(), fgets(), fgetc(), etc.,
    .	There is no white space in the print after the colons (:).
    .	Include comment to your code that explains what each section of it does. 
*******************************************************************************/
#include <stdio.h>

/* Constants so behavior is easy to change */
#define MIN_VALUE 1            /* lowest allowed secret/guess */
#define MAX_VALUE 1000         /* highest allowed secret/guess */
#define MAX_GUESSES 10         /* attempts allowed for Player 2 */

int main()
{
    /*
     * Program overview:
     * - Player 1 types a secret integer in the allowed range.
     * - Player 2 has up to MAX_GUESSES attempts to guess the secret.
     * Input is read line-by-line using fgets() and parsed with sscanf() so
     * the program can validate and handle malformed input cleanly.
     */

    int secret = 0;           /* stores Player 1's chosen secret number */
    char line[128];           /* input buffer for reading lines from stdin */

    /*
     * Loop until Player 1 provides a valid integer within the allowed range.
     * We keep prompting on EOF, parse errors, or out-of-range values.
     */
    while (1) {
        /* Prompt Player 1 for a secret number. The prompt ends with a newline. */
        printf("Player 1, enter a number between %d and %d:\n", MIN_VALUE, MAX_VALUE);

        /* Read a line of input into 'line'. fgets returns NULL on EOF or error. */
        if (fgets(line, sizeof line, stdin) == NULL) {
            /* If input was closed or an error occurred, inform and retry. */
            printf("That number is out of range.\n");
            continue; /* ask again */
        }

        /* Try to parse an integer from the input line. sscanf returns the number
         * of successfully matched items; we expect exactly 1 for a valid integer.
         */
        if (sscanf(line, "%d", &secret) != 1) {
            /* Not a valid integer (e.g., blank line or non-digit characters). */
            printf("That number is out of range.\n");
            continue; /* ask again */
        }

        /* Check that the parsed integer falls inside the allowed range. */
        if (secret < MIN_VALUE || secret > MAX_VALUE) {
            printf("That number is out of range.\n");
            continue; /* ask again */
        }

        /* If we reach here, 'secret' is valid and we can proceed. */
        break;
    }

    /*
     * Now handle Player 2's attempts. 'remaining' counts how many guesses remain.
     * The loop continues until Player 2 guesses correctly or runs out of attempts.
     */
    int remaining = MAX_GUESSES;
    while (remaining > 0) {
        /* Use the ternary operator to print "guess" vs "guesses" correctly. */
        printf("Player 2, you have %d %s remaining.\n", remaining, (remaining == 1) ? "guess" : "guesses");
        printf("Enter your guess:\n");

        int guess; /* will hold Player 2's parsed guess */

        /* Read one line of input for the guess. On EOF or read error fgets returns NULL. */
        if (fgets(line, sizeof line, stdin) == NULL) {
            /* Treating read failure like invalid input; prompt again without consuming an attempt. */
            printf("That number is out of range.\n");
            continue; /* do not decrement 'remaining' */
        }

        /* Parse the integer guess from the line. If parsing fails, it's invalid. */
        if (sscanf(line, "%d", &guess) != 1) {
            /* Not an integer (e.g., letters or empty line). */
            printf("That number is out of range.\n");
            continue; /* invalid guesses do not count against attempts */
        }

        /* Validate numeric range for the guess; out-of-range guesses are rejected
         * and do not consume one of the allowed attempts.
         */
        if (guess < MIN_VALUE || guess > MAX_VALUE) {
            printf("That number is out of range.\n");
            continue; /* do not decrement 'remaining' */
        }

        /* At this point, 'guess' is a valid in-range integer. Compare with secret. */
        if (guess == secret) {
            /* Correct guess: announce winner and exit immediately with status 0. */
            printf("Player 2 wins.\n");
            return 0;
        } else if (guess > secret) {
            /* Guess is higher than the secret. */
            printf("Too high.\n");
        } else {
            /* Guess is lower than the secret. */
            printf("Too low.\n");
        }

        /* A valid but incorrect guess consumes one attempt. */
        remaining--;
    }

    /* If we exit the loop normally, Player 2 used all attempts without guessing. */
    printf("Player 1 wins.\n");

    /* Return 0 to indicate normal program termination. */
    return 0;
}
