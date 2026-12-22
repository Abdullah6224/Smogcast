
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <chrono>
#include <iomanip>

using namespace std;

const int ROWS = 480;
const int COLS = 480;
const int HOURS = 48;

const double DX = 250.0;
const double K = 50.0;
const double LAMBDA = 0.0; // Temporary assumption: no decay

const string INITIAL_FILE =
    "SmogCast_Dataset_M/initial_conditions.csv";

const string FORCING_FILE =
    "SmogCast_Dataset_M/hourly_forcing.csv";

const string OUTPUT_FILE = "final_grid_M.csv";

struct Forcing {
    double emission = 0.0;
    double windU = 0.0;
    double windV = 0.0;
};

int main() {

    const int CELLS = ROWS * COLS;
    const long long EXPECTED_FORCING =
        static_cast<long long>(HOURS) * CELLS;

    vector<double> current(CELLS, 0.0);
    vector<double> next(CELLS, 0.0);

    vector<Forcing> forcing(EXPECTED_FORCING);

    // Track whether every expected input position appears once.
    vector<bool> initialSeen(CELLS, false);
    vector<bool> forcingSeen(EXPECTED_FORCING, false);

    // ------------------------------------------------
    // 1. LOAD INITIAL PM2.5 GRID
    // ------------------------------------------------

    ifstream initialFile(INITIAL_FILE);

    if (!initialFile.is_open()) {
        cerr << "Error: Cannot open initial_conditions.csv\n";
        return 1;
    }

    string line;
    getline(initialFile, line);

    int initialCount = 0;

    while (getline(initialFile, line)) {

        if (line.empty())
            continue;

        stringstream ss(line);

        string rowText, colText, valueText;

        if (!getline(ss, rowText, ',') ||
            !getline(ss, colText, ',') ||
            !getline(ss, valueText, ',')) {

            cerr << "Error: Invalid initial grid CSV record.\n";
            return 1;
        }

        int row = stoi(rowText);
        int col = stoi(colText);
        double value = stod(valueText);

        if (row < 0 || row >= ROWS ||
            col < 0 || col >= COLS) {

            cerr << "Error: Invalid initial grid position.\n";
            return 1;
        }

        int index = row * COLS + col;

        if (initialSeen[index]) {
            cerr << "Error: Duplicate initial grid position: "
                 << row << "," << col << '\n';
            return 1;
        }

        initialSeen[index] = true;
        current[index] = value;
        initialCount++;
    }

    initialFile.close();

    if (initialCount != CELLS) {
        cerr << "Error: Incorrect number of initial grid cells.\n";
        return 1;
    }

    for (int i = 0; i < CELLS; i++) {
        if (!initialSeen[i]) {
            cerr << "Error: Missing initial grid cell.\n";
            return 1;
        }
    }

    // ------------------------------------------------
    // 2. LOAD HOURLY ENVIRONMENTAL FORCING
    // ------------------------------------------------

    ifstream forcingFile(FORCING_FILE);

    if (!forcingFile.is_open()) {
        cerr << "Error: Cannot open hourly_forcing.csv\n";
        return 1;
    }

    getline(forcingFile, line);

    long long forcingCount = 0;

    double maxWindU = 0.0;
    double maxWindV = 0.0;

    while (getline(forcingFile, line)) {

        if (line.empty())
            continue;

        stringstream ss(line);

        string hourText, rowText, colText;
        string emissionText, uText, vText;
        string temperatureText, humidityText;

        if (!getline(ss, hourText, ',') ||
            !getline(ss, rowText, ',') ||
            !getline(ss, colText, ',') ||
            !getline(ss, emissionText, ',') ||
            !getline(ss, uText, ',') ||
            !getline(ss, vText, ',') ||
            !getline(ss, temperatureText, ',') ||
            !getline(ss, humidityText, ',')) {

            cerr << "Error: Invalid hourly forcing CSV record.\n";
            return 1;
        }

        int hour = stoi(hourText);
        int row = stoi(rowText);
        int col = stoi(colText);

        if (hour < 0 || hour >= HOURS ||
            row < 0 || row >= ROWS ||
            col < 0 || col >= COLS) {

            cerr << "Error: Invalid forcing record position.\n";
            return 1;
        }

        long long index =
            static_cast<long long>(hour) * CELLS
            + row * COLS + col;

        if (forcingSeen[index]) {
            cerr << "Error: Duplicate forcing record at hour "
                 << hour << ", row " << row
                 << ", column " << col << '\n';
            return 1;
        }

        forcingSeen[index] = true;

        forcing[index].emission = stod(emissionText);
        forcing[index].windU = stod(uText);
        forcing[index].windV = stod(vText);

        maxWindU = max(maxWindU,
                       abs(forcing[index].windU));

        maxWindV = max(maxWindV,
                       abs(forcing[index].windV));

        forcingCount++;
    }

    forcingFile.close();

    if (forcingCount != EXPECTED_FORCING) {
        cerr << "Error: Incorrect number of forcing records.\n";
        return 1;
    }

    for (long long i = 0; i < EXPECTED_FORCING; i++) {
        if (!forcingSeen[i]) {
            cerr << "Error: Missing hourly forcing record.\n";
            return 1;
        }
    }

    cout << "Input validation completed successfully.\n";
    cout << "Initial grid records: " << initialCount << '\n';
    cout << "Forcing records: " << forcingCount << '\n';

    // ------------------------------------------------
    // 3. CALCULATE STABLE TIME STEP
    // ------------------------------------------------

    double denominator =
        (maxWindU + maxWindV) / DX
        + (4.0 * K) / (DX * DX);

    if (denominator <= 0.0) {
        cerr << "Error: Invalid stability calculation.\n";
        return 1;
    }

    double stabilityLimit = 0.9 / denominator;

    int stepsPerHour =
        static_cast<int>(ceil(3600.0 / stabilityLimit));

    double dt = 3600.0 / stepsPerHour;

    cout << fixed << setprecision(3);

    cout << "\nSmogCast Serial Simulation\n";
    cout << "--------------------------\n";
    cout << "Grid: " << ROWS << " x " << COLS << '\n';
    cout << "Forecast: " << HOURS << " hours\n";
    cout << "Maximum wind U: " << maxWindU << " m/s\n";
    cout << "Maximum wind V: " << maxWindV << " m/s\n";
    cout << "Stability limit: " << stabilityLimit << " seconds\n";
    cout << "Steps per hour: " << stepsPerHour << '\n';
    cout << "Selected time step: " << dt << " seconds\n";

    // ------------------------------------------------
    // 4. RUN THE SERIAL SIMULATION
    // ------------------------------------------------

    auto startTime = chrono::high_resolution_clock::now();

    long long totalSteps = 0;

    for (int hour = 0; hour < HOURS; hour++) {

        double elapsedInHour = 0.0;

        while (elapsedInHour < 3600.0 - 1e-9) {

            double step = min(dt, 3600.0 - elapsedInHour);

            for (int row = 0; row < ROWS; row++) {

                for (int col = 0; col < COLS; col++) {

                    int index = row * COLS + col;

                    double center = current[index];

                    int northRow = max(row - 1, 0);
                    int southRow = min(row + 1, ROWS - 1);
                    int westCol = max(col - 1, 0);
                    int eastCol = min(col + 1, COLS - 1);

                    double north =
                        current[northRow * COLS + col];

                    double south =
                        current[southRow * COLS + col];

                    double west =
                        current[row * COLS + westCol];

                    double east =
                        current[row * COLS + eastCol];

                    // Diffusion: five-point Laplacian
                    double diffusion =
                        K * (north + south + east + west
                        - 4.0 * center) / (DX * DX);

                    const Forcing& f =
                        forcing[hour * CELLS + index];

                    // First-order upwind advection
                    double dCdx;

                    if (f.windU >= 0.0)
                        dCdx = (center - west) / DX;
                    else
                        dCdx = (east - center) / DX;

                    double dCdy;

                    if (f.windV >= 0.0)
                        dCdy = (center - north) / DX;
                    else
                        dCdy = (south - center) / DX;

                    double advection =
                        f.windU * dCdx + f.windV * dCdy;

                    // Convert hourly emissions to per-second rate
                    double source = f.emission / 3600.0;

                    // Explicit Euler update
                    double change =
                        diffusion
                        - advection
                        - LAMBDA * center
                        + source;

                    next[index] =
                        max(0.0, center + step * change);
                }
            }

            // Swap current and next grids
            current.swap(next);

            elapsedInHour += step;
            totalSteps++;
        }
    }

    auto endTime = chrono::high_resolution_clock::now();

    double executionTime =
        chrono::duration<double>(endTime - startTime).count();

    // ------------------------------------------------
    // 5. SAVE FINAL PM2.5 GRID
    // ------------------------------------------------

    ofstream outputFile(OUTPUT_FILE);

    if (!outputFile.is_open()) {
        cerr << "Error: Cannot create final_grid_M.csv\n";
        return 1;
    }

    outputFile << "row,col,pm25_ug_m3\n";
    outputFile << setprecision(10);

    double total = 0.0;
    double maximum = 0.0;

    for (int row = 0; row < ROWS; row++) {

        for (int col = 0; col < COLS; col++) {

            double value = current[row * COLS + col];

            outputFile << row << ","
                       << col << ","
                       << value << "\n";

            total += value;
            maximum = max(maximum, value);
        }
    }

    outputFile.close();

    // ------------------------------------------------
    // 6. DISPLAY RESULTS
    // ------------------------------------------------

    double average = total / CELLS;

    cout << "\nSimulation Completed Successfully!\n";
    cout << "-----------------------------------\n";

    cout << "Total time steps: " << totalSteps << '\n';
    cout << "Final average PM2.5: " << average << " ug/m3\n";
    cout << "Final maximum PM2.5: " << maximum << " ug/m3\n";
    cout << "Execution time: " << executionTime << " seconds\n";

    cout << "\nOutput saved to: " << OUTPUT_FILE << '\n';

    return 0;
}
