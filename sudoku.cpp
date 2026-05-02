#include <algorithm> //used in find(), a function that determines when a number appears in a vector.
#include <cctype> //Cell inputs such as "g8" are processed using `toupper()` and `isspace()`.
#include <iomanip> 
#include <iostream>
#include <sstream>
#include <string> // for string variables
#include <vector> //For vector arrays, use hint lists and a 9x9 grid.

using namespace std;

class Cell {
private:
    int value;                        // 0 indicate an empty cell.
    bool isFixed;                     // true means this came from the original puzzle.
    vector<int> colHints;             // Possible values in column.
    vector<int> rowHints;             // Possible values based in row.
    vector<int> boxHints;             // Based only on the 3x3 box, possible values.
    vector<int> consolidatedHints;    // Row, column, and box hint intersection.

    bool contains(const vector<int>& values, int target) const {
        // Check if the target number exists inside the vector.
        return find(values.begin(), values.end(), target) != values.end();
    }

public:
    Cell() {
        // Start every cell as empty and editable.
        value = 0;
        isFixed = false;

        // Start all hint lists with no values.
        colHints.clear();
        rowHints.clear();
        boxHints.clear();
        consolidatedHints.clear();
    }

    int getValue() const {
        // Return the current number in the cell.
        return value;
    }

    void setValue(int newValue) {
        // Store a new number in the cell.
        value = newValue;
    }

    bool getIsFixed() const {
        // Return true if the cell came from the original puzzle.
        return isFixed;
    }

    void setIsFixed(bool fixedStatus) {
        // Set whether the cell is fixed or editable.
        isFixed = fixedStatus;
    }

    void setColumnHints(const vector<int>& hints) {
        // Save the possible numbers based on the column.
        colHints = hints;
    }

    void setRowHints(const vector<int>& hints) {
        // Save the possible numbers based on the row.
        rowHints = hints;
    }

    void setBoxHints(const vector<int>& hints) {
        // Save the possible numbers based on the 3x3 box.
        boxHints = hints;
    }

    /*
        This is the final hint generator.
        A number becomes a consolidated hint only if it exists in ALL THREE:
        rowHints, colHints, and boxHints.
    */
    void refreshConsolidatedHints() {
        // Remove old consolidated hints before making a new list.
        consolidatedHints.clear();

        if (value != 0) {
            return; // Filled cells do not need possible-answer hints.
        }

        // Test numbers 1 to 9 and keep only numbers valid in row, column, and box.
        for (int number = 1; number <= 9; number++) {
            if (contains(rowHints, number) &&
                contains(colHints, number) &&
                contains(boxHints, number)) {
                consolidatedHints.push_back(number);
            }
        }
    }

    vector<int> getColumnHints() const {
        // Return the column hint list.
        return colHints;
    }

    vector<int> getRowHints() const {
        // Return the row hint list.
        return rowHints;
    }

    vector<int> getBoxHints() const {
        // Return the box hint list.
        return boxHints;
    }

    vector<int> getConsolidatedHints() const {
        // Return the final possible answers for this cell.
        return consolidatedHints;
    }

    /*
        Returns all four hint arrays in this order:
        0 - Column Hints
        1 - Row Hints
        2 - Box Hints
        3 - Consolidated Hints
    */
    vector<vector<int> > getAllHints() const {
        vector<vector<int> > allHints;

        // Add each hint list in the required order.
        allHints.push_back(colHints);
        allHints.push_back(rowHints);
        allHints.push_back(boxHints);
        allHints.push_back(consolidatedHints);

        return allHints;
    }
};

class SudokuBoard {
private:
    vector<vector<Cell> > grid;
    vector<vector<Cell> > originalGrid;

    vector<int> buildMissingNumbers(const vector<int>& existingValues) const {
        vector<int> missingNumbers;

        // Add numbers that are not already used.
        for (int number = 1; number <= 9; number++) {
            if (find(existingValues.begin(), existingValues.end(), number) == existingValues.end()) {
                missingNumbers.push_back(number);
            }
        }

        return missingNumbers;
    }

    /*
        Row Values Retriever:
        Scans one row, finds numbers missing from that row, then gives that
        row-hint list only to the empty cells in that row.
    */
    void recalculateRowHints(int row) {
        vector<int> rowValues;

        // Collect all filled numbers in this row.
        for (int col = 0; col < 9; col++) {
            int value = grid[row][col].getValue();
            if (value != 0) {
                rowValues.push_back(value);
            }
        }

        // Find numbers that can still appear in this row.
        vector<int> missingNumbers = buildMissingNumbers(rowValues);

        // Give row hints only to empty cells.
        for (int col = 0; col < 9; col++) {
            if (grid[row][col].getValue() == 0) {
                grid[row][col].setRowHints(missingNumbers);
            } else {
                grid[row][col].setRowHints(vector<int>());
            }
        }
    }

    /*
        Column Values Retriever:
        Same idea as the row retriever, but it only touches one column.
    */
    void recalculateColumnHints(int col) {
        vector<int> columnValues;

        // Collect all filled numbers in this column.
        for (int row = 0; row < 9; row++) {
            int value = grid[row][col].getValue();
            if (value != 0) {
                columnValues.push_back(value);
            }
        }

        // Find numbers that can still appear in this column.
        vector<int> missingNumbers = buildMissingNumbers(columnValues);

        // Give column hints only to empty cells.
        for (int row = 0; row < 9; row++) {
            if (grid[row][col].getValue() == 0) {
                grid[row][col].setColumnHints(missingNumbers);
            } else {
                grid[row][col].setColumnHints(vector<int>());
            }
        }
    }

    /*
        Box Values Retriever:
        Finds the 3x3 box that contains (row, col), then recalculates the
        box-hint list only for cells inside that box.
    */
    void recalculateBoxHints(int row, int col) {
        // Find the top-left corner of the 3x3 box.
        int startRow = (row / 3) * 3;
        int startCol = (col / 3) * 3;
        vector<int> boxValues;

        // Collect all filled numbers in this 3x3 box.
        for (int r = startRow; r < startRow + 3; r++) {
            for (int c = startCol; c < startCol + 3; c++) {
                int value = grid[r][c].getValue();
                if (value != 0) {
                    boxValues.push_back(value);
                }
            }
        }

        // Find numbers that can still appear in this box.
        vector<int> missingNumbers = buildMissingNumbers(boxValues);

        // Give box hints only to empty cells in the same box.
        for (int r = startRow; r < startRow + 3; r++) {
            for (int c = startCol; c < startCol + 3; c++) {
                if (grid[r][c].getValue() == 0) {
                    grid[r][c].setBoxHints(missingNumbers);
                } else {
                    grid[r][c].setBoxHints(vector<int>());
                }
            }
        }
    }

    /*
        Reactive engine:
        When one cell changes, only the affected row, affected column, and
        affected 3x3 box are recalculated. Then only those affected cells
        refresh their consolidated hints.
    */
    void reactiveUpdate(int row, int col) {
        // Track which cells need updated consolidated hints.
        vector<vector<bool> > affected(9, vector<bool>(9, false));

        // Update the three areas affected by the changed cell.
        recalculateRowHints(row);
        recalculateColumnHints(col);
        recalculateBoxHints(row, col);

        // Mark the whole row as affected.
        for (int c = 0; c < 9; c++) {
            affected[row][c] = true;
        }

        // Mark the whole column as affected.
        for (int r = 0; r < 9; r++) {
            affected[r][col] = true;
        }

        // Find the changed cell's 3x3 box.
        int startRow = (row / 3) * 3;
        int startCol = (col / 3) * 3;

        // Mark all cells inside the same 3x3 box as affected.
        for (int r = startRow; r < startRow + 3; r++) {
            for (int c = startCol; c < startCol + 3; c++) {
                affected[r][c] = true;
            }
        }

        // Refresh final hints only for affected cells.
        for (int r = 0; r < 9; r++) {
            for (int c = 0; c < 9; c++) {
                if (affected[r][c]) {
                    grid[r][c].refreshConsolidatedHints();
                }
            }
        }
    }

    void fullBoardRecalculation() {
        // Recalculate row hints for every row.
        for (int row = 0; row < 9; row++) {
            recalculateRowHints(row);
        }

        // Recalculate column hints for every column.
        for (int col = 0; col < 9; col++) {
            recalculateColumnHints(col);
        }

        // Recalculate box hints for every 3x3 box.
        for (int row = 0; row < 9; row += 3) {
            for (int col = 0; col < 9; col += 3) {
                recalculateBoxHints(row, col);
            }
        }

        // Rebuild final hints for every cell.
        for (int row = 0; row < 9; row++) {
            for (int col = 0; col < 9; col++) {
                grid[row][col].refreshConsolidatedHints();
            }
        }
    }

    bool isCoordinateInsideBoard(int row, int col) const {
        // Check if row and column are both valid board indexes.
        return row >= 0 && row < 9 && col >= 0 && col < 9;
    }

public:
    SudokuBoard() {
        // Create a 9x9 board for the current puzzle and the original puzzle.
        grid = vector<vector<Cell> >(9, vector<Cell>(9));
        originalGrid = vector<vector<Cell> >(9, vector<Cell>(9));
    }

    bool isBoardComplete() const {
        // Look for any empty cell.
        for (int row = 0; row < 9; row++) {
            for (int col = 0; col < 9; col++) {
                if (grid[row][col].getValue() == 0) {
                    return false;
                }
            }
        }

        // If no empty cell was found, the board is complete.
        return true;
    }

    /*
        Input Interface:
        Loads a 9x9 puzzle. Non-zero values become fixed cells, then the
        original puzzle is saved for the reset feature.
    */
    void loadPuzzle(const vector<vector<int> >& puzzle) {
        // Copy puzzle values into the board.
        for (int row = 0; row < 9; row++) {
            for (int col = 0; col < 9; col++) {
                int value = puzzle[row][col];

                // Reset the cell before placing the puzzle value.
                grid[row][col] = Cell();
                grid[row][col].setValue(value);
                grid[row][col].setIsFixed(value != 0);
            }
        }

        // Save the starting board and calculate all hints.
        originalGrid = grid;
        fullBoardRecalculation();
        originalGrid = grid; // Keep original values plus the freshly generated original hints.
    }

    /*
        Translator of Cell Address :
        Converts addresses like A1, D4, or G8 into array coordinates.
        Example: G8 becomes row 6, column 7.
    */
    bool translateAddress(const string& address, int& row, int& col) const {
        string cleaned = "";

        // Remove spaces and convert letters to uppercase.
        for (char ch : address) {
            if (!isspace(static_cast<unsigned char>(ch))) {
                cleaned += static_cast<char>(toupper(static_cast<unsigned char>(ch)));
            }
        }

        // A valid address must have one letter and one number.
        if (cleaned.length() != 2) {
            return false;
        }

        char rowLetter = cleaned[0];
        char colDigit = cleaned[1];

        // Make sure the letter and number are inside the board range.
        if (rowLetter < 'A' || rowLetter > 'I' || colDigit < '1' || colDigit > '9') {
            return false;
        }

        // Convert the address into 0-based array indexes.
        row = rowLetter - 'A';
        col = colDigit - '1';
        return true;
    }

    bool isFixedCell(int row, int col) const {
        // Invalid coordinates are treated as not fixed.
        if (!isCoordinateInsideBoard(row, col)) {
            return false;
        }

        return grid[row][col].getIsFixed();
    }

    bool isEmptyCell(int row, int col) const {
        // Invalid coordinates are treated as not empty.
        if (!isCoordinateInsideBoard(row, col)) {
            return false;
        }

        return grid[row][col].getValue() == 0;
    }

    int getCellValue(int row, int col) const {
        // Return 0 if the coordinate is invalid.
        if (!isCoordinateInsideBoard(row, col)) {
            return 0;
        }

        return grid[row][col].getValue();
    }

    vector<int> getColumnHints(int row, int col) const {
        // Return the column hints for the chosen cell.
        return grid[row][col].getColumnHints();
    }

    vector<int> getRowHints(int row, int col) const {
        // Return the row hints for the chosen cell.
        return grid[row][col].getRowHints();
    }

    vector<int> getBoxHints(int row, int col) const {
        // Return the box hints for the chosen cell.
        return grid[row][col].getBoxHints();
    }

    vector<int> getConsolidatedHints(int row, int col) const {
        // Return the final hints for the chosen cell.
        return grid[row][col].getConsolidatedHints();
    }

    /*
        Answer Validation:
        The user's answer is valid only if it appears in the target cell's
        consolidated hint array.
    */
    bool isAnswerInConsolidatedHints(int row, int col, int answer) const {
        // Get the final possible answers for this cell.
        vector<int> possibleAnswers = getConsolidatedHints(row, col);

        // Accept the answer only if it is in the final hint list.
        return find(possibleAnswers.begin(), possibleAnswers.end(), answer) != possibleAnswers.end();
    }

    /*
        Cell Value Assignment:
        If the answer passes validation, place it in the grid and immediately
        run reactiveUpdate(row, col).
    */
    bool applyAnswer(int row, int col, int answer, string& message) {
        // Stop if the cell address is outside the board.
        if (!isCoordinateInsideBoard(row, col)) {
            message = "Invalid cell address.";
            return false;
        }

        // Stop if the player tries to change an original puzzle cell.
        if (grid[row][col].getIsFixed()) {
            message = "That cell is fixed because it belongs to the original puzzle.";
            return false;
        }

        // Stop if the cell already has an answer.
        if (grid[row][col].getValue() != 0) {
            message = "That cell already has a value. Reset the puzzle if you want to start over.";
            return false;
        }

        // Stop if the answer is not a Sudoku number.
        if (answer < 1 || answer > 9) {
            message = "Answer must be from 1 to 9.";
            return false;
        }

        // Stop if the answer is not allowed by the final hint list.
        if (!isAnswerInConsolidatedHints(row, col, answer)) {
            message = "Invalid answer. It is not inside the cell's Consolidated Hints.";
            return false;
        }

        // Place the accepted answer and update affected hints.
        grid[row][col].setValue(answer);
        grid[row][col].setIsFixed(false);
        reactiveUpdate(row, col);

        message = "Answer accepted. Reactive update completed for affected row, column, and box only.";
        return true;
    }

    void resetPuzzle() {
        // Restore the saved original puzzle.
        grid = originalGrid;

        // Recalculate hints after restoring the board.
        fullBoardRecalculation();
    }

    void displayBoard() const {
        cout << "\n       1 2 3   4 5 6   7 8 9\n";

        // Print each row of the board.
        for (int row = 0; row < 9; row++) {
            if (row == 3 || row == 6) {
                cout << "     ------+-------+------\n";
            }

            cout << "  " << static_cast<char>('A' + row) << "    ";

            // Print each cell value in the current row.
            for (int col = 0; col < 9; col++) {
                int value = grid[row][col].getValue();
                char displayValue = value == 0 ? ' ' : static_cast<char>('0' + value);

                cout << displayValue;

                // Add visual dividers after every 3 columns.
                if (col == 2 || col == 5) {
                    cout << " | ";
                } else if (col != 8) {
                    cout << " ";
                }
            }

            cout << "\n";
        }
    }
};

class GameManager {
private:
    SudokuBoard board;

    vector<vector<int> > defaultPuzzle() const {
        // This is the sample puzzle used when the player does not enter one.
        vector<vector<int> > puzzle = {
            {1, 0, 0, 0, 0, 0, 5, 0, 0},
            {0, 0, 8, 0, 5, 4, 0, 9, 7},
            {0, 0, 0, 0, 3, 0, 2, 0, 6},
            {8, 9, 0, 0, 0, 0, 0, 0, 0},
            {0, 1, 5, 0, 4, 0, 9, 7, 0},
            {0, 0, 0, 0, 0, 0, 0, 5, 2},
            {6, 0, 7, 0, 1, 0, 0, 0, 0},
            {5, 2, 0, 9, 7, 0, 3, 0, 0},
            {0, 0, 9, 0, 0, 0, 0, 0, 5}
        };

        return puzzle;
    }

    vector<vector<int> > readCustomPuzzle() const {
        // Start with an empty 9x9 puzzle.
        vector<vector<int> > puzzle(9, vector<int>(9, 0));

        cout << "\nEnter your Sudoku puzzle row by row.\n";
        cout << "Use 0 for empty cells. Example row: 1 0 0 0 0 0 5 0 0\n\n";

        // Ask the user to enter one row at a time.
        for (int row = 0; row < 9; row++) {
            bool validRow = false;

            // Repeat until the row has 9 valid numbers.
            while (!validRow) {
                string input;
                stringstream ss;
                int value;
                vector<int> rowValues;

                cout << "Row " << static_cast<char>('A' + row) << ": ";
                getline(cin, input);
                ss.str(input);

                // Read all numbers typed in the row.
                while (ss >> value) {
                    rowValues.push_back(value);
                }

                // A Sudoku row must have exactly 9 numbers.
                if (rowValues.size() != 9) {
                    cout << "Please enter exactly 9 numbers.\n";
                    continue;
                }

                validRow = true;

                // Check that each number is from 0 to 9.
                for (int col = 0; col < 9; col++) {
                    if (rowValues[col] < 0 || rowValues[col] > 9) {
                        cout << "Each number must be from 0 to 9 only.\n";
                        validRow = false;
                        break;
                    }
                }

                // Save the row if it is valid.
                if (validRow) {
                    puzzle[row] = rowValues;
                }
            }
        }

        return puzzle;
    }

    void printVectorAsArray(const string& label, const vector<int>& values) const {
        // Print the label and start the array format.
        cout << "  " << left << setw(22) << label << ": [";

        // Print each number in the vector.
        for (size_t i = 0; i < values.size(); i++) {
            cout << values[i];
            if (i + 1 < values.size()) {
                cout << ", ";
            }
        }

        cout << "]\n";
    }

    int readMenuChoice() const {
        string input;
        int choice;

        cout << "\nChoose option: ";
        getline(cin, input);
        stringstream ss(input);

        // Return the typed number if it can be read.
        if (ss >> choice) {
            return choice;
        }

        // Return 0 so the menu can show an invalid option message.
        return 0;
    }

    bool askForCellAddress(int& row, int& col) const {
        string address;

        cout << "Enter cell address (example: G8): ";
        getline(cin, address);

        // Convert the typed address into row and column indexes.
        if (!board.translateAddress(address, row, col)) {
            cout << "Invalid address. Use row letters A-I and columns 1-9, like D4.\n";
            return false;
        }

        return true;
    }

    bool askForAnswer(int& answer) const {
        string input;
        stringstream ss;

        cout << "Enter answer (1-9): ";
        getline(cin, input);
        ss.str(input);

        // Make sure the answer is a number from 1 to 9.
        if (!(ss >> answer) || answer < 1 || answer > 9) {
            cout << "Invalid answer. Please enter a number from 1 to 9.\n";
            return false;
        }

        return true;
    }

public:
    void initializePuzzle() {
        string choice;

        cout << "Sudoku Puzzle Analyzer\n";
        cout << "1. Use sample puzzle\n";
        cout << "2. Enter my own puzzle\n";
        cout << "Choose starting puzzle: ";
        getline(cin, choice);

        // Load a custom puzzle only when the user chooses option 2.
        if (choice == "2") {
            board.loadPuzzle(readCustomPuzzle());
            cout << "Custom puzzle loaded.\n";
        } else {
            board.loadPuzzle(defaultPuzzle());
            cout << "Sample puzzle loaded.\n";
        }
    }

    /*
        Step 3.6 Print Values:
        Shows the four hint arrays for the chosen cell.
    */
    void printCellHints(int row, int col) const {
        char rowLetter = static_cast<char>('A' + row);
        int columnNumber = col + 1;

        cout << "\n============================================================\n";
        cout << "Cell Address        : " << rowLetter << columnNumber << "\n";
        cout << "Array Coordinates   : Row " << row << ", Column " << col << "\n";
        cout << "Current Value       : ";

        // Show Empty when the cell has no value.
        if (board.getCellValue(row, col) == 0) {
            cout << "Empty\n";
        } else {
            cout << board.getCellValue(row, col) << "\n";
        }

        cout << "Fixed Cell          : " << (board.isFixedCell(row, col) ? "Yes" : "No") << "\n\n";

        // Print all hint lists for the selected cell.
        printVectorAsArray("1. Column Hints", board.getColumnHints(row, col));
        printVectorAsArray("2. Row Hints", board.getRowHints(row, col));
        printVectorAsArray("3. Box Hints", board.getBoxHints(row, col));
        printVectorAsArray("4. Consolidated Hints", board.getConsolidatedHints(row, col));

        cout << "============================================================\n";
    }

    void provideAnswerForCell() {
        int row;
        int col;
        int answer;
        string message;

        // Stop if the user enters an invalid cell address.
        if (!askForCellAddress(row, col)) {
            return;
        }

        // Show hints before asking for the answer.
        printCellHints(row, col);

        // Stop if the user enters an invalid answer.
        if (!askForAnswer(answer)) {
            return;
        }

        // Try to place the answer on the board.
        bool accepted = board.applyAnswer(row, col, answer, message);
        cout << message << "\n";

        // Show the updated board only when the answer is accepted.
        if (accepted) {
            board.displayBoard();
            if (board.isBoardComplete()) {
                cout << "\nSUDOKU COMPLETED!\n";
            }
        }
    }

    void checkAnotherCell() const {
        int row;
        int col;

        // Stop if the user enters an invalid cell address.
        if (!askForCellAddress(row, col)) {
            return;
        }

        // Show the hints for the selected cell.
        printCellHints(row, col);
    }

    void resetPuzzle() {
        // Restore the puzzle to its original state.
        board.resetPuzzle();
        cout << "Puzzle reset to the original grid. Full-board hints were recalculated.\n";
        board.displayBoard();
    }

    void displayMenu() const {
        cout << "\n================ MENU ================\n";
        cout << "1. Provide an answer for this cell\n";
        cout << "2. Check another cell\n";
        cout << "3. Reset the Puzzle\n";
        cout << "4. Exit the application\n";
        cout << "======================================\n";
    }

    void runGameLoop() {
        int choice;
        bool running = true;

        // Show the board before the menu starts.
        board.displayBoard();

        // Keep showing the menu until the user exits.
        while (running) {
            displayMenu();
            choice = readMenuChoice();

            // Run the selected menu action.
            switch (choice) {
                case 1:
                    provideAnswerForCell();
                    break;
                case 2:
                    checkAnotherCell();
                    break;
                case 3:
                    resetPuzzle();
                    break;
                case 4:
                    running = false;
                    cout << "Exiting Sudoku Puzzle Analyzer. Goodbye!\n";
                    break;
                default:
                    cout << "Invalid option. Please choose from 1 to 4.\n";
                    break;
            }
        }
    }
};

int main() {
    GameManager game;

    // Set up the puzzle first.
    game.initializePuzzle();

    // Start the menu loop.
    game.runGameLoop();

    return 0;
}
