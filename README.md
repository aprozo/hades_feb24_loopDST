# HADES feb24 γγ analysis, ECAL π⁰-peak calibration

    E_cell = p0 + exp(p1 + p2·ToT)                    (HEmcCal ToT of each cluster cell)
    E1     = sectorScale(sector, t) · Σ E_cell
    E      = f(E1) · E1

- `ecal_pi0_peak_calibration/auau800_feb24.root`
- `ecal_pi0_peak_calibration/auau800_apr25.root`

```bash
# vae25.hpc.gsi.de
. ./defall.sh
make
./sendScript.sh 800MeV 060
```

Output: `/lustre/hades/user/$USER/feb24/800MeV_060_EvtMixBetterClas_PtYBins_pi0PeakCalibration/`
