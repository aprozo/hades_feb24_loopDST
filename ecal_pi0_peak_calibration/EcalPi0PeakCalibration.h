#ifndef ECAL_PI0_PEAK_CALIBRATION_H
#define ECAL_PI0_PEAK_CALIBRATION_H
// E_cell = p0 + exp(p1 + p2 * ToT)               (pi0 cell factor included)
// E1     = sectorScale(sector, t) * sum E_cell
// E      = f(E1) * E1

#include "hcategory.h"
#include "hemccal.h"
#include "hemccluster.h"
#include "hemcdetector.h"
#include "hlocation.h"
#include "htime.h"
#include "TFile.h"
#include "TGraph.h"
#include "TH1.h"
#include "TH2.h"
#include "TMath.h"
#include "TSystem.h"
#include <cstdlib>
#include <iostream>

class EcalPi0PeakCalibration {
	TH2 * totPar[3];
	TH1 * sectorScale[6];
	TGraph * nonlinearity;
	Int_t positionOfCell[255];

	static TObject * get(TFile & file, const TString & name)
	{
		TObject * object = file.Get(name);
		if (!object) {
			std::cerr << "EcalPi0PeakCalibration: no " << name << " in " << file.GetName() << std::endl;
			exit(1);
		}
		if (object->InheritsFrom(TH1::Class())) ((TH1 *) object)->SetDirectory(0);
		return object;
	}

public:
	explicit EcalPi0PeakCalibration(const TString & fileName)
	{
		TFile file(fileName);
		if (file.IsZombie()) {
			std::cerr << "EcalPi0PeakCalibration: cannot open " << fileName << std::endl;
			exit(1);
		}
		for (Int_t i = 0; i < 3; i++) totPar[i] = (TH2 *) get(file, Form("hToTPar%d", i));
		for (Int_t sector = 0; sector < 6; sector++) sectorScale[sector] = (TH1 *) get(file, Form("hSectorTimeScale_sec%d", sector));
		nonlinearity = (TGraph *) get(file, "gNonlinearity");
		for (Int_t cell = 0; cell < 255; cell++) positionOfCell[cell] = -1;
		for (Int_t position = 0; position < 163; position++) positionOfCell[HEmcDetector::getCellFromPosition(position)] = position;
	}

	static Double_t beamTime(const TString & fileName)
	{
		TString type;
		Int_t year, day, hour, minute, second, eventBuilder;
		HTime::splitFileName(HTime::stripFileName(gSystem->BaseName(fileName)), type, year, day, hour, minute, second, eventBuilder);
		return day + (hour + (minute + second / 60.) / 60.) / 24.;
	}

	Double_t cellEnergy(Int_t sector, Int_t position, Double_t tot) const
	{
		const Int_t bin = totPar[0]->GetBin(sector + 1, position + 1);
		return totPar[0]->GetBinContent(bin) + TMath::Exp(totPar[1]->GetBinContent(bin) + totPar[2]->GetBinContent(bin) * tot);
	}

	Double_t scaleOfSector(Int_t sector, Double_t t) const
	{
		const Int_t timeBin = sectorScale[sector]->FindFixBin(t);
		if (timeBin < 1 || timeBin > sectorScale[sector]->GetNbinsX()) return 1;
		return sectorScale[sector]->GetBinContent(timeBin);
	}

	Double_t energy(HEmcCluster * cluster, HCategory * calCategory, Double_t t) const
	{
		const Int_t sector = cluster->getSector();
		Double_t sum = 0;
		for (Int_t index = 0; index < cluster->getNCells(); index++) {
			const Int_t cell = cluster->getCell(index);
			if (cell < 0 || cell >= 255 || positionOfCell[cell] < 0) continue;
			HLocation location;
			location.set(2, sector, cell);
			HEmcCal * cal = (HEmcCal *) calCategory->getObject(location);
			if (!cal) continue;

			sum += cellEnergy(sector, positionOfCell[cell], cal->getWidth());
		}
		sum *= scaleOfSector(sector, t);
		const Double_t first = nonlinearity->GetX()[0], last = nonlinearity->GetX()[nonlinearity->GetN() - 1];
		return sum * nonlinearity->Eval(TMath::Range(first, last, sum));
	}
};
#endif
