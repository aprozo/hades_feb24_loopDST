#ifndef ECAL_PI0_PEAK_CALIBRATION_H
#define ECAL_PI0_PEAK_CALIBRATION_H
// E1 = (p0 + exp(p1 + p2 * ToT)) * sectorScale(sector, t)
// E  = f(E1) * E1

#include "TFile.h"
#include "TH1.h"
#include "TH2.h"
#include "TGraph.h"
#include "TMath.h"
#include "TSystem.h"
#include "htime.h"
#include <cstdlib>
#include <iostream>

class EcalPi0PeakCalibration {
	TH2 * totPar[3];
	TH1 * sectorScale[6];
	TGraph * nonlinearity;

	static TObject * get(TFile & file, const TString & name)
	{
		TObject * object = file.Get(name);
		if (!object) { std::cerr << "EcalPi0PeakCalibration: no " << name << " in " << file.GetName() << std::endl; exit(1); }
		if (object->InheritsFrom(TH1::Class())) ((TH1 *) object)->SetDirectory(0);
		return object;
	}

public:
	explicit EcalPi0PeakCalibration(const TString & fileName)
	{
		TFile file(fileName);
		if (file.IsZombie()) { std::cerr << "EcalPi0PeakCalibration: cannot open " << fileName << std::endl; exit(1); }
		for (Int_t i = 0; i < 3; i++) totPar[i] = (TH2 *) get(file, Form("hToTPar%d", i));
		for (Int_t sector = 0; sector < 6; sector++) sectorScale[sector] = (TH1 *) get(file, Form("hSectorTimeScale_sec%d", sector));
		nonlinearity = (TGraph *) get(file, "gNonlinearity");
	}

	static Double_t beamTime(const TString & fileName)
	{
		TString type; Int_t year, day, hour, minute, second, eventBuilder;
		HTime::splitFileName(HTime::stripFileName(gSystem->BaseName(fileName)), type, year, day, hour, minute, second, eventBuilder);
		return day + (hour + (minute + second / 60.) / 60.) / 24.;
	}

	Double_t energy(Int_t sector, Int_t position, Double_t tot, Double_t t) const
	{
		const Int_t cell = totPar[0]->GetBin(sector + 1, position + 1);
		Double_t e = totPar[0]->GetBinContent(cell) + TMath::Exp(totPar[1]->GetBinContent(cell) + totPar[2]->GetBinContent(cell) * tot);

		const Int_t timeBin = sectorScale[sector]->FindFixBin(t);
		if (timeBin >= 1 && timeBin <= sectorScale[sector]->GetNbinsX()) e *= sectorScale[sector]->GetBinContent(timeBin);

		const Int_t last = nonlinearity->GetN() - 1;
		return e * nonlinearity->Eval(TMath::Range(nonlinearity->GetX()[0], nonlinearity->GetX()[last], e));
	}
};
#endif
