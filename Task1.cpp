#include <iostream>
#include <cstdlib>
#include <ctime>

using namespace std;

int main()
{
    // Initialize random number generator
    srand(time(0));

    // Generate a random number between 1 and 100
    int randomNumber = rand() % 100 + 1;

    int guess;

    cout << "===== Guess the Number Game =====" << endl;
    cout << "I have chosen a number between 1 and 100." << endl;

    do
    {
        cout << "Enter your guess: ";
        cin >> guess;

        if (guess > randomNumber)
        {
            cout << "Too high! Try again." << endl;
        }
        else if (guess < randomNumber)
        {
            cout << "Too low! Try again." << endl;
        }
        else
        {
            cout << "Congratulations! You guessed the correct number: "
                 << randomNumber << endl;
        }

    } while (guess != randomNumber);

    return 0;
}