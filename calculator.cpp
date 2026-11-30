
#include <iostream>
#include <cmath>
#include <string>
using namespace std;
int main() {
    int choice;
    double num1, num2;
    string a;
    cout << "=== Scientific Calculator ===\n";
    cout << "1. Add (+)\n";
    cout << "2. Subtract (-)\n";
    cout << "3. Multiply (*)\n";
    cout << "4. Division (/)\n";
    cout << "5. Power (x^y)\n";
    cout << "6. Square Root (sqrt)\n";
    cout << "7. Sine (sin)\n";
    cout << "8. Cosine (cos)\n";
    cout << "9. Tangent (tan)\n";
    cout << "10. Natural Log (ln)\n";
    cout << "11. Base-10 Log (log10)\n";
    while (true) {
        cout << "\nEnter your choice (1-11): ";
        cin >> choice;
        switch (choice) {
            case 1:
                cout << "Enter two numbers: ";
                cin >> num1 >> num2;
                cout << "Result: " << num1 + num2 << endl;
                break;
            case 2:
                cout << "Enter two numbers: ";
                cin >> num1 >> num2;
                cout << "Result: " << num1 - num2 << endl;
                break;
            case 3:
                cout << "Enter two numbers: ";
                cin >> num1 >> num2;
                cout << "Result: " << num1 * num2 << endl;
                break;
            case 4:
                cout << "Enter two numbers: ";
                cin >> num1 >> num2;
                if (num2 != 0)
                    cout << "Result: " << num1 / num2 << endl;
                else
                    cout << "Error: Cannot divide by zero!" << endl;
                break;
            case 5:
                cout << "Enter base and exponent: ";
                cin >> num1 >> num2;
                cout << "Result: " << pow(num1, num2) << endl;
                break;
            case 6:
                cout << "Enter a number: ";
                cin >> num1;
                if (num1 >= 0)
                    cout << "Result: " << sqrt(num1) << endl;
                else
                    cout << "Error: Negative input!" << endl;
                break;
            case 7:
                cout << "Enter angle in radians: ";
                cin >> num1;
                cout << "Result: " << sin(num1) << endl;
                break;
            case 8:
                cout << "Enter angle in radians: ";
                cin >> num1;
                cout << "Result: " << cos(num1) << endl;
                break;
            case 9:
                cout << "Enter angle in radians: ";
                cin >> num1;
                cout << "Result: " << tan(num1) << endl;
                break;
            case 10:
                cout << "Enter a positive number: ";
                cin >> num1;
                if (num1 > 0)
                    cout << "Result: " << log(num1) << endl;
                else
                    cout << "Error: Input must be positive!" << endl;
                break;
            case 11:
                cout << "Enter a positive number: ";
                cin >> num1;
                if (num1 > 0)
                    cout << "Result: " << log10(num1) << endl;
                else
                    cout << "Error: Input must be positive!" << endl;
                break;
            default:
                cout << "Invalid choice!" << endl;
                break;
        }

        cout << "\nEnter q to quit or any other key to continue: ";
        cin >> a;
        if (a == "q" || a == "Q") {
            cout << "Calculator closed!" << endl;
            break;
        }
    }
    return 0;
}
