# SmogCast – M-Tier Serial Baseline

## 1. Overview

This folder contains the serial C++ implementation of the SmogCast air-quality simulation for the M-tier dataset.

The simulation models PM2.5 concentration across a 480 × 480 grid over a 48-hour forecast period.

## 2. Folder Contents

- `serial_simulation.cpp` – Serial simulation source code with input validation.
- `serial_simulation.exe` – Compiled executable.
- `final_grid_M.csv` – Final PM2.5 concentration grid.
- `SmogCast_Dataset_M/initial_conditions.csv` – Initial PM2.5 concentration data.
- `SmogCast_Dataset_M/hourly_forcing.csv` – Hourly emissions and wind forcing data.
- `SmogCast_Dataset_M/metadata.json` – Dataset metadata.

## 3. Compilation

Run from this directory:

```powershell
g++ -O2 -std=c++17 serial_simulation.cpp -o serial_simulation.exe
```

## 4. Execution

Run:

```powershell
.\serial_simulation.exe
```

The program validates the input records before starting the simulation.

## 5. Input Validation Results

The updated program successfully validated:

| Validation item | Result |
|---|---:|
| Initial grid records | 230,400 |
| Forcing records | 11,059,200 |
| Duplicate-record checks | Passed |
| Missing-record checks | Passed |
| Overall input validation | Successful |

## 6. Simulation Configuration

| Parameter | Value |
|---|---:|
| Grid dimensions | 480 × 480 |
| Forecast duration | 48 hours |
| Grid spacing | 250 m |
| Diffusion coefficient (K) | 50 m²/s |
| Decay coefficient (λ) | 0 |
| Maximum wind U | 3.4 m/s |
| Maximum wind V | 1.8 m/s |
| Stability limit | 37.5 seconds |
| Steps per hour | 96 |
| Selected time step | 37.5 seconds |
| Total time steps | 4,608 |

## 7. Final Simulation Results

The latest successful execution produced:

| Metric | Result |
|---|---:|
| Final average PM2.5 | 128.192 µg/m³ |
| Final maximum PM2.5 | 130.997 µg/m³ |
| Execution time | 19.651 seconds |
| Output file | `final_grid_M.csv` |

## 8. Output Verification

The generated output file was checked successfully.

- Expected grid records: 230,400
- Actual CSV line count: 230,401
- Header: `row,col,pm25_ug_m3`
- First data row: `0,0,127.4243456`

The additional line is the CSV header.

## 9. Numerical Method

The serial implementation uses:

- Two-dimensional advection-diffusion model.
- First-order upwind advection.
- Five-point finite-difference diffusion stencil.
- Explicit time integration.
- Separate current and next grid arrays.
- Grid swapping after each time step.
- Non-negative concentration clamping.

## 10. Implementation Limitations

This is the Phase 1 serial baseline, not the complete project.

The current implementation does not yet provide:

- OpenMP, MPI, or CUDA parallelization.
- Ensemble simulation.
- District-level statistics.
- Population-weighted exposure calculations.
- Top-20 hotspot reporting.
- Ensemble probability calculations.
- Hourly district advisory outputs.

Temperature and humidity fields are present in the forcing dataset but are not used in the current numerical calculations.

The decay coefficient is set to zero because a specific value was not established in the supplied implementation inputs. These limitations should be considered when interpreting the results.

## 11. Conclusion

The M-tier serial baseline completed successfully using the supplied 480 × 480 dataset. Input validation passed, all 4,608 simulation time steps were completed, and the final concentration grid was generated and verified.

This implementation provides the serial reference for subsequent parallelization and performance comparison.