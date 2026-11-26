#include "Includes.h" // A lot of header files from Root and Hydra
#include "emcdef.h"
#include <algorithm>
#include <cmath>
#include <unordered_set>
#include <set>
#include <vector>
#include "EcalSetupCells.h" //ecal cells layout
#include "hdst.h"
#include "/u/harabasz/myhydralibs-newmixer-generic/eventmixer/heventmixer.h"
//#include "/u/harabasz/myhydralibs-newmixer-generic/eventmixer/heventmixer_backup.h"
//#include "eventclassifier.h"
#include "./eventclassifier.h"

using namespace std; // cout - The most important debugging tool ;D

void readParContainers();

static Float_t Adc3_new[6][163];
static Float_t Adc0_new[6][163];
static Float_t Adc1_new[6][163];
static Float_t Adc2_new[6][163];
static Float_t Toff_new[6][163];
static Float_t Twc0_new[6][163];
static Float_t Twc1_new[6][163];
static Float_t Twc2_new[6][163];
/*
 TH1F *h_corr_en[6][163];

 Float_t  getEnCorr(int sec, int cell, float en_cls) {

 int binX     = h_corr_en[sec][cell]->GetXaxis()->FindBin(en_cls);
 Float_t corr = h_corr_en[sec][cell]->GetBinContent(binX);

 Float_t enCorr = corr;


 return enCorr;

 }
 */
TH1F *h_corr_en[6][163];
TH1F *hglobal_enCorr;

Float_t getEnCorr(int sec, int cell, float geantMom) {

    // Sector 0 has no correction in the input file.
    // Use sector 1 correction instead.
    int corrSec = (sec == 0) ? 1 : sec;

    int binX = h_corr_en[corrSec][cell]->GetXaxis()->FindBin(geantMom);
    Float_t corr = h_corr_en[corrSec][cell]->GetBinContent(binX);

    int binX1 = hglobal_enCorr->GetXaxis()->FindBin(geantMom);
    Float_t corr1= hglobal_enCorr->GetBinContent(binX1);

    Float_t enCorr = corr+corr1;

    return enCorr;

}

void readParContainers(){

    // TString oldFileName("./EmcCalPar_gen1_080725_fullCalibration.txt");
    //   TString oldFileName("./EmcCalPar_feb24_gen0c_060-064_110924.txt");
    TString oldFileName("./EmcCalPar_feb24_gen3_day60-64_pol_230726_fullCalibration.txt"); // for feb24
    //    TString oldFileName("./EmcCalPar_apr25_gen3_pol_180826_fullCalibration.txt"); // for apr25
    ifstream inFile1;
    inFile1.open(oldFileName);
    if (inFile1.fail()) { cout << "-E- main : File " << oldFileName << " does not exist!" << endl;
	return ; }
    Float_t too[978],e0o[978],e1o[978],e2o[978],e3o[978],tw0o[978],tw1o[978],tw2o[978];
    Int_t sector,cc;
    Float_t n1;
    Char_t line1[1000];
    TString strLine1;
    do {
	inFile1.getline(line1,1000); // [EmcCalPar]
	strLine1 = line1;
    }
    while(!strLine1.Contains("[EmcCalPar]"));
    for (Int_t sec=0;sec<6;sec++) {
	for (Int_t mod=0;mod<163;mod++) {
	    Int_t i=sec*163+mod;
	    inFile1.getline(line1,1000); // # event 1 out 435
	    sscanf(line1,"%d\t %d\t %f\t %f\t %f\t %f\t %g\t %g\t %g\t%g\n",&sector,&cc,&e3o[i],&too[i],&e0o[i],&e1o[i],&e2o[i],&tw0o[i],&tw1o[i],&tw2o[i]);
	    Adc0_new[sec][mod] = e0o[i];
	    Adc1_new[sec][mod] = e1o[i];
	    Adc2_new[sec][mod] = e2o[i];
	    Adc3_new[sec][mod] = e3o[i];
	    Toff_new[sec][mod] = too[i];
	    Twc0_new[sec][mod] = tw0o[i];
	    Twc1_new[sec][mod] = tw1o[i];
	    Twc2_new[sec][mod] = tw2o[i];

	    if (inFile1.eof()) break;
	}
    }
}


//================================================================================
// Main Function of the Macro with 4 parameters
// 1. Depends on value of 4th parameter:
//   -1 (default): Comma separated DST file list to run the macro on the cluster
//   -2: Regular expression string describing DST files to be added
//   -3: Name / Path of a file containing one DST file per line to be added
//   Any other case: Unused
// 2. Name / Path of the outputfile to be created
// 3. Amount of events to process (-1 means all events)
// 4. If positive amount of random DST files to select, otherwise see 1st parameter.
//================================================================================
Int_t LoopDSTs_DiPhoton_feb24_enCorr(TString input = "", TString outFile = "temp.root", Long64_t nEventsDesired = -1, Int_t nInFiles = -1) {
    //--------------------------------------------------------------------------------
    // Initialization of the global ROOT object and the Hades Loop
    // The Hades Loop used as an interface to the DST data (Basically a container of a TChain).
    // kTRUE - The global HADES object is being created if not existing
    //--------------------------------------------------------------------------------

    Bool_t Ecal_recalibration = kTRUE; // if recalibration is needed kTRUE kFALSE

    TROOT trDSTAnalysis("trDSTAnalysis", "Simple DST analysis Macro");
    new HLoop(kTRUE); // Later accessed via the global gLoop variable!

    //--------------------------------------------------------------------------------
    // The following block finds / adds the input DST files to the HLoop
    //--------------------------------------------------------------------------------
    if (nInFiles == -1)
	gLoop->addMultFiles(input); // Add files from comma separated list
    else if (nInFiles == -2)
	gLoop->addFiles(input);     // Add files matching a regular expression string
    else if (nInFiles == -3)
	gLoop->addFilesList(input); // Add files from a specified file containing a list (one path per line)
    else {
	// input is ignored - select nInFiles random files
	//TString inputPath = "/lustre/hades/dst/apr12/gen10/108/root";              // Comment this line in for Apr12 Au+Au 1.23A GeV data
	TString inputPath = "/lustre/hades/dst/feb24/gen2/Au+Au/800MeV/1850A/063/01/root/"; // Comment this line in for Mar19 Ag+Ag 1.58A GeV data

	TSystemDirectory* inputDir = new TSystemDirectory("inputDir", inputPath);
	TList*            filelist = inputDir->GetListOfFiles();

	if (!filelist) {
	    cerr << "ERROR: Check input directory: " << inputPath.Data() << endl;
	    return 1;
	}

	for (Int_t i = 0; i <= filelist->LastIndex() && nInFiles > 0; i++) {
	    if (((TSystemFile*) filelist->At(i))->IsDirectory())
		continue;

	    TString FileName = ((TSystemFile*) filelist->At(i))->GetName();
	    if (FileName.Contains("rejected")) // Skip files which contain only rejected events
		continue;

	    gLoop->addFile(inputPath + "/" + FileName);
	    --nInFiles;
	}
    }

    //----------------------------------------------------------------------------------------------------
    // Initialize the sector filelist to sort out bad runs
    //----------------------------------------------------------------------------------------------------
    //gLoop->readSectorFileList("/lustre/hades/user/sspies/SectorFileLists/Apr12AuAu1230_Gen10_Hadrons.list"); // Comment this line in for Apr12 Au+Au 1.23A GeV data
    //    gLoop->readSectorFileList("/lustre/hades/user/sspies/SectorFileLists/Mar19AgAg1580_Gen6.list");          // Comment this line in for Mar19 Ag+Ag 1.58A GeV data
    //gLoop->readSectorFileList("/lustre/hades/user/sspies/SectorFileLists/Mar19AgAg1230_Gen6.list");          // Comment this line in for Mar19 Ag+Ag 1.23A GeV data

    //----------------------------------------------------------------------------------------------------
    // Tell the global HADES object which beamtime to use (This information should be present in the DSTs yet it has to be set manually)
    //----------------------------------------------------------------------------------------------------
    TString beamtime     = "feb24";


    gHades->setBeamTimeID(HADES::kFeb24); // Comment in for Mar19 data
    HRuntimeDb *rtdb = gHades -> getRuntimeDb();
    Int_t refId = 18100; // feb24 highfield; (1850A, 0.8AGeV)

    readParContainers();

    //--------------------------------------------------------------------------------
    // Booking the categories to be read from the DST files.
    // By default all categories are booked therefore -* (Unbook all) first and book the ones needed
    // All required categories have to be booked except the global Event Header which is always booked
    //--------------------------------------------------------------------------------
    //if(!gLoop->setInput("-*,+HParticleCand,+HParticleEvtInfo")) {
    if(!gLoop->setInput("")) {
	cerr << "ERROR: Failed to book categories!" << endl;
	return 1;
    }

    //--------------------------------------------------------------------------------
    // Setting the cache size of the HLoop internal TChain to read data from the DSTs
    // Improves performance of the lustre storage by decreasing load on lustre META servers
    //--------------------------------------------------------------------------------
    gLoop->getChain()->SetCacheSize(8ll*1024ll*1024ll); // 8 MB
    gLoop->getChain()->AddBranchToCache("*", kTRUE);
    gLoop->getChain()->StopCacheLearningPhase();

    gLoop->printCategories(); // Just for informative purposes

    //--------------------------------------------------------------------------------
    // Get category pointers (They have to be booked!)
    //--------------------------------------------------------------------------------

    TLorentzVector gamma;


    HParticleEvtInfo *particleInfo;
    HEmcCluster *cluster;
    HEmcCal *emc_cal;

    HCategory* hcParticleEvtInfo = (HCategory*) HCategoryManager::getCategory(catParticleEvtInfo);
    HCategory* hcParticleCand    = (HCategory*) HCategoryManager::getCategory(catParticleCand);
    HCategory *emcClusterCat     = (HCategory *)HCategoryManager::getCategory(catEmcCluster);
    HCategory *particleInfoCat   = (HCategory *)HCategoryManager::getCategory(catParticleEvtInfo);
    HCategory *emcCalCat         = (HCategory *)HCategoryManager::getCategory(catEmcCal);
    HCategory* start2HitCat      = (HCategory *)HCategoryManager::getCategory(catStart2Hit);

    HIterator * iterStart = (HIterator *) start2HitCat->MakeIterator("native");



    if (!hcParticleEvtInfo || !hcParticleCand || !emcClusterCat || !particleInfoCat || !emcCalCat || !start2HitCat) { // If a required category does not exist the macro makes no sense

	cerr << "ERROR: Required category is missing!" << endl;
	return 1;
    }

    //================================================================================================================================================================
    // Put your object declarations here
    //================================================================================================================================================================
    TFile* out = new TFile(outFile.Data(),"RECREATE");
    out->cd();

    TH1D* hPhotonBeta_allhits      = new TH1D("hPhotonBeta_allhits", "Beta of photon", 200, 0, 2);

    // energy histograms
    TH1D* hPhotonBeta_en125        = new TH1D("hPhotonBeta_en125", "Energy > 125MeV", 200, 0, 2);

    // no RPC matched
    TH1D* hPhotonBeta_noRPC        = new TH1D("hPhotonBeta_noRPC", "Beta of photon with RPC cut", 200, 0, 2);

    // RPC + energy cut
    TH1D* hPhotonBeta_noRPC_en125  = new TH1D("hPhotonBeta_noRPC_en125", "RPC + Energy > 125MeV", 200, 0, 2);

    // no ParticleCandidate matched
    TH1D* hPhotonBeta_noParCand         = new TH1D("hPhotonBeta_noParCand", "no ParticleCandidate matched", 200, 0, 2);

    //ParCandMatch + energy cuts
    TH1D* hPhotonBeta_noParCand_en125   = new TH1D("hPhotonBeta_noParCand_en125", "ParCandMatch + Energy > 125 meV", 200, 0, 2);

    // ParCandMatch + RPC cut
    TH1D* hPhotonBeta_noRPC_noParCand   = new TH1D("hPhotonBeta_noRPC_noParCand", "ParCandMatch + RPC", 200, 0, 2);

    // all cuts together
    TH1D* hPhotonBeta_noRPC_noParCand_en125 = new TH1D("hPhotonBeta_noRPC_noParCand_en125", "ParCandMatch + RPC + Energy > 125 meV", 200, 0, 2);


    // photon energy histograms
    TH1D* hPhotonEnergy = new TH1D("hPhotonEnergy", "Photon energy;Energy [MeV];Counts", 200, 0, 2000);
    TH2D* hPhotonEnergyBeta = new TH2D("hPhotonEnergyBeta", "Energy vs. Beta;Energy [MeV];#beta", 200, 0, 2000, 200, 0, 2);

    //diphoton decayding 2gammas histograms
    // energy cut 50 MeV
    TH1D* hmass125	  = new TH1D("hmass125", "pi0 mass, Energy > 125 MeV", 200, 0, 400);
    TH1D* hmassCB125	  = new TH1D("hmassCB125", "pi0 mass GGCB, Energy > 125 MeV", 200, 0, 400);
    TH1D* hmass125_op10	  = new TH1D("hmass125_op10", "pi0 mass, Energy > 125 MeV", 200, 0, 400);
    TH1D* hmassCB125_op10 = new TH1D("hmassCB125_op10", "pi0 mass GGCB, Energy > 125 MeV", 200, 0, 400);
    TH2D* hmomangl125	  = new TH2D("hmomangl125", "Momentum vs. opening angle, Energy > 125 MeV", 200, 0, 1000, 200, 0, 180);
    TH2D* htransrap125	  = new TH2D("htransrap125", "Transverse mass vs. rapidity, Energy > 125 MeV", 200, 0, 1000, 200, 0, 2);

    TH2D* hPtY125	 = new TH2D("hPtY125", "Transverse mass vs. rapidity, Energy > 125 MeV", 200, 0, 1000, 200, 0, 2);
    TH2D* hPtYCB125	 = new TH2D("hPtYCB125", "Transverse mass vs. rapidity, Energy > 125 MeV", 200, 0, 1000, 200, 0, 2);
    TH2D* hPtY125_op10	 = new TH2D("hPtY125_op10", "Transverse mass vs. rapidity, Energy > 125 MeV", 200, 0, 1000, 200, 0, 2);
    TH2D* hPtYCB125_op10 = new TH2D("hPtYCB125_op10", "Transverse mass vs. rapidity, Energy > 125 MeV", 200, 0, 1000, 200, 0, 2);


    TH2D* hMassPt125_op10   = new TH2D("hMassPt125_op10", "Transverse mass vs. mass, Energy > 125 MeV", 200, 0, 1000, 200, 0, 400);
    TH2D* hMassPtCB125_op10 = new TH2D("hMassPtCB125_op10", "Transverse mass vs. mass, Energy > 125 MeV", 200, 0, 1000, 200, 0, 400);
    TH2D* hMassPt125	    = new TH2D("hMassPt125", "Transverse mass vs. mass, Energy > 125 MeV", 200, 0, 1000, 200, 0, 400);
    TH2D* hMassPtCB125	    = new TH2D("hMassPtCB125", "Transverse mass vs. mass, Energy > 125 MeV", 200, 0, 1000, 200, 0, 400);


    //    Int_t ptbins = 40; // for pi0
    Int_t ptbins = 40.; // for eta
    Int_t ptmin  = 0;
    Int_t ptmax  = 1000;

    Int_t ybins    = 10.; // for eta
    Double_t ymin  = 0.8;  //0.015
    Double_t ymax  = 1.8;  //2.015

    Double_t PtBinSize = (ptmax-ptmin)/ptbins; // MeV/bin
    Double_t YBinSize  = (ymax-ymin)/ybins;  // rapidity/bin


    TH2F *enCorrP = new TH2F("enCorrP","enCorrP",50,0,500,50,0,500);
    TH2F *enNoCorrP = new TH2F("enNoCorrP","enNoCorrP",50,0,500,50,0,500);

    TH2F *creation = new TH2F("creation","creation",20,0,20,20,0,20);


    Int_t massbins = 100;
    Int_t massmin  = 0;
    Int_t massmax  = 1000;
    TString HistName;
    TH1F *MassPtY[40][20];
    TH1F *MassPtYCB[40][20];
    TH1F *MassPtY_op10[40][20];
    TH1F *MassPtYCB_op10[40][20];

    Int_t YBin=0;
    Int_t PtBin=0;
    Int_t MtBin=0;

    for (Int_t ptindex = 0; ptindex < ptbins; ptindex++)
    {
	for (Int_t yindex = 0; yindex < ybins; yindex++)
	{
	    HistName = "Mass_pt";
	    HistName += ptindex;
	    HistName += "_y";
	    HistName += yindex;
	    MassPtY[ptindex][yindex] = new TH1F(HistName.Data(),HistName.Data(),massbins,massmin,massmax);

	    HistName = "MassCB_pt";
	    HistName += ptindex;
	    HistName += "_y";
	    HistName += yindex;
	    MassPtYCB[ptindex][yindex] = new TH1F(HistName.Data(),HistName.Data(),massbins,massmin,massmax);

            // with opening angle cut

	    HistName = "MassOp10_pt";
	    HistName += ptindex;
	    HistName += "_y";
	    HistName += yindex;
	    MassPtY_op10[ptindex][yindex] = new TH1F(HistName.Data(),HistName.Data(),massbins,massmin,massmax);

	    HistName = "MassCBOp10_pt";
	    HistName += ptindex;
	    HistName += "_y";
	    HistName += yindex;
	    MassPtYCB_op10[ptindex][yindex] = new TH1F(HistName.Data(),HistName.Data(),massbins,massmin,massmax);

	}
    }


    TFile *corrInput = new TFile("enLossCorrRPC_ep_em.root","read");
    if (!corrInput || corrInput->IsZombie()) {
	std::cerr << "Error opening file" << endl;
    }

    TH1F *henlossRPC_ep=(TH1F*)corrInput->Get("henlossRPC_ep");


    //--------------------------------------------------------------------------------
    // The following counter histogram is used to gather some basic information on the analysis
    //--------------------------------------------------------------------------------
    enum eCounters {
	cNumAllEvents      = 1,
	cNumSelectedEvents = 2,
	cNumAllTracks      = 3,
	cNumSelectedTracks = 4
    };

    TH1D* hCounter = new TH1D("hCounter", "", 4, 0., 4.);

    hCounter->GetXaxis()->SetBinLabel(1, "All Events");
    hCounter->GetXaxis()->SetBinLabel(2, "Selected Events");
    hCounter->GetXaxis()->SetBinLabel(3, "All Tracks");
    hCounter->GetXaxis()->SetBinLabel(4, "Selected Tracks");

    hCounter->Fill(-1., 0.); // For whatever reason this is required to merge the histogram correctly!


    HGenericEventMixerObj<TLorentzVector> eventmixer;
    eventmixer.setPIDs(1,1,7);
    eventmixer.setBuffSize(20);
    eventmixer.setEventClassifier(eventClassifierMultRPhiTarget);


    //--------------------------------------------------------------------------------
    // Creating and initializing the track sorter and a simple stopwatch object
    //--------------------------------------------------------------------------------
    HParticleTrackSorter hpts;
    hpts.init();

    //--------------------------------------------------------------------------------
    // The amount of events to be processed
    //--------------------------------------------------------------------------------
    Long64_t nEvents = gLoop->getEntries();
    if (nEventsDesired < nEvents && nEventsDesired >= 0) nEvents = nEventsDesired;

    //--------------------------------------------------------------------------------
    // The global event loop which loops over all events in the DST files added to HLoop
    // The loop breaks if the end is reached
    //--------------------------------------------------------------------------------
    for (Long64_t event = 0; event < nEvents; ++event) {
	if (gLoop->nextEvent(event) <= 0) {
	    cout << " Last event processed " << endl;
	    break;
	}

	//--------------------------------------------------------------------------------
	// Just the progress of the analysis
	//--------------------------------------------------------------------------------
	HTool::printProgress(event, nEvents, 1, "Analyzed events: ");

	//--------------------------------------------------------------------------------
	// The Event Header Object containing general information
	//-------------------------------------------------------------------------------
	HEventHeader* heh = gLoop->getEventHeader();
	particleInfo = HCategoryManager::getObject(particleInfo, particleInfoCat, 0);
	Float_t EventVertexZ = heh->getVertexReco().getZ();
	Float_t EventVertexY = heh->getVertexReco().getY();
	Float_t EventVertexX = heh->getVertexReco().getX();


	//--------------------------------------------------------------------------------
	// Reject calibration, beginrun, endrun, ... events - Only for real data Events - Comment out for Simulations!
	//--------------------------------------------------------------------------------
	if (heh->getId() != 1) continue;

	//--------------------------------------------------------------------------------
	// Getting the amount of tracks (Particle Candidates), the Particle event Info object and the reconstructed global event vertex
	//--------------------------------------------------------------------------------
	Int_t nTracks            = hcParticleCand->getEntries();
	Int_t nEmcClusters       = emcClusterCat->getEntries();

	HParticleEvtInfo* hpei   = (HParticleEvtInfo*) hcParticleEvtInfo->getObject(0);
	HGeomVector hgvEvtVertex = heh->getVertexReco().getPos();

	//--------------------------------------------------------------------------------
	// Discarding bad events with multiple criteria and counting amount of all / good events
	//--------------------------------------------------------------------------------
	hCounter->AddBinContent(cNumAllEvents);

	if (!hpei->isGoodEvent(  Particle::kGoodVertexClust
			       | Particle::kGoodVertexCand
			       | Particle::kGoodSTART
			       //| Particle::kNoPileUpSTART // Comment out for Mar19 gen4+ data!
			       | Particle::kNoFlashMDC // Comment out for Apr12 data!
			       | Particle::kGoodTRIGGER
			       | Particle::kNoVETO
			       | Particle::kGoodSTARTVETO
			       | Particle::kGoodSTARTMETA
			       | Particle::kNoSTART // Comment out for Apr12 or Mar19 gen3- data!
			      )
	   )
	    continue;

	//--------------------------------------------------------------------------------
	// Additionally discard events with >= 5 NStartCluster (Without counting the primary cluster)
	// Use only for Apr12 gen10+ and Mar19 gen6+ data - Not available for earlier generations.
	//--------------------------------------------------------------------------------
	//        if (hpei->getNStartCluster() >= 5) continue;

	hCounter->AddBinContent(cNumSelectedEvents);

	//
	//--------------------------------------------------------------------------------
	// Resetting the track sorter and selecting hadrons ranked by Chi2 Runge Kutta
	//--------------------------------------------------------------------------------
	hpts.cleanUp();
	hpts.resetFlags(kTRUE, kTRUE, kTRUE, kTRUE); // Reset all 4 sorting flags
	hpts.fill(HParticleTrackSorter::selectHadrons); // Preselect hadrons
	hpts.selectBest(Particle::kIsBestRKSorter, Particle::kIsHadronSorter); // Sort Hadron according to Chi2RK

	std::vector<TLorentzVector> photon125;

	//--------------------------------------------------------------------------------
	// The loop over all tracks (Particle Candidates in the current event
	//--------------------------------------------------------------------------------

	Int_t firedEcalModules[6][163]; // [sector][cell]

	for (int i = 0; i < 6; i++) {
	    for (int j = 0; j < 163; j++) {
		firedEcalModules[i][j] = 0;
	    }
	}

	//============================================================================================================================
	//  TRACK LOOP (particleCands)
	//============================================================================================================================
	for (Int_t track = 0; track < nTracks; track++) {
	    HParticleCand* hpc = (HParticleCand*) hcParticleCand->getObject(track);
	    //--------------------------------------------------------------------------------
	    // Discarding all tracks that have been discarded by the track sorter and
	    // counting all / good tracks
	    //--------------------------------------------------------------------------------
	    //  hCounter->Fill(cNumAllTracks);
	    if (!hpc->isFlagBit(Particle::kIsUsed)) continue;

	    //   hCounter->Fill(cNumSelectedTracks);

	    //-------------------------------------------------------------------------------------
	    // Track variables
	    //-------------------------------------------------------------------------------------
	    Int_t emcIndex = hpc->getEmcInd();

	    //-----------------------------------------------------------------------
	    // ECAl fake matches
	    //-----------------------------------------------------------------------
	    if (emcIndex >= 0) {
		cluster =
		    dynamic_cast<HEmcCluster *>(emcClusterCat->getObject(emcIndex));
		Int_t sector = cluster->getSector();
		Int_t cell = EcalSetup::getSystemMap(cluster->getCell()); // function from EcalSetupCells
		firedEcalModules[sector][cell]++;
	    }
	}

	//======================================================================================================
	// ECAL loop (emcClusters)
	//======================================================================================================

	Float_t start_time=-1000;
	HStart2Hit *startHit;
	iterStart->Reset();
	while ((startHit = (HStart2Hit *) iterStart->Next()) != 0)
	{
	    start_time = startHit->getTime();
	}



	for (Int_t cls = 0; cls < nEmcClusters; cls++) {

	    cluster = dynamic_cast<HEmcCluster *>(emcClusterCat->getObject(cls));

	    Int_t size      = cluster->getNCells(); // number of cells triggered by the
	    Int_t sector    = cluster->getSector();; // number of cells triggered by the
	    Float_t energy  = cluster->getEnergy();
	    Float_t time    = cluster->getTime(); // time of flight of the particle,

	    if(size!=1) continue;

	    //cout<<"before recalibration"<<endl;
	    //cout<<"energy : "<<energy<<" time :  "<<time<<endl;

	    // recalibration for FEB24

	    Int_t nEcals = emcCalCat->getEntries();
	    Double_t time_lead_emccal=-1000.;
	    Double_t tot_emccal=-1000;
	    Double_t twc=-1000;
	    Double_t energy_twc=-1000;
	    Double_t energy_calibrated;
	    Double_t time_calibrated;

	    //Int_t cell = cluster->getCell();
	    Int_t cell     = EcalSetup::getSystemMap(cluster->getCell());


	    for (Int_t cal = 0; cal < nEcals; cal++) {
		emc_cal =
		    HCategoryManager::getObject(emc_cal, emcCalCat, cal);

		if(cell==EcalSetup::getSystemMap(emc_cal->getCell()) && sector==emc_cal->getSector()) {
		    tot_emccal=emc_cal->getWidth();
		    time_lead_emccal=emc_cal->getLead();
		}
	    }

	    //energy with new calibration
	    // exponential
	    // energy_calibrated=Adc0_new[sector][cell]+TMath::Exp(Adc1_new[sector][cell]+Adc2_new[sector][cell]*tot_emccal);


	    // pol 
	    energy_calibrated =
		Adc0_new[sector][cell]
		+ Adc1_new[sector][cell] * tot_emccal
		+ Adc2_new[sector][cell] * TMath::Power(tot_emccal,2)
		+ Adc3_new[sector][cell] * TMath::Power(tot_emccal,3);

	    // std::cout << "[DEBUG] energy_calibrated = " << energy_calibrated << std::endl;

	    //time with new calibration
	    time_lead_emccal = time_lead_emccal - start_time;
	    energy_twc = energy_calibrated;

	    if (energy_twc < 0) twc = 0;
	    else if (energy_twc > 600 && gHades->getBeamTimeID() > HADES::kFeb22) energy_twc = 600;

	    twc=Twc0_new[sector][cell]+Twc1_new[sector][cell]*energy_twc+Twc2_new[sector][cell]/TMath::Sqrt(energy_twc);

	    time_calibrated = time_lead_emccal + Toff_new[sector][cell]-twc;

	    if (Ecal_recalibration) {
		energy = energy_calibrated;
		time = time_calibrated;
	    }

	    // this is Izas corrections, but not applied at the moment.
	    Float_t corr_ep=0, corr_em=0, corr_epem=0;

	    Int_t binX_ep = henlossRPC_ep->GetXaxis()->FindBin(energy);
	    corr_ep = henlossRPC_ep->GetBinContent(binX_ep);

	    // new energy after additional correction of energy loos of leptons
	    // ----------------------------   comment back this line if you want to have
            // ----------------------------   energy loss correction from Iza applied
	    //energy = energy+corr_ep;

	    // end of recalibration for FEB24


	    if(cell <10)  continue; // why he applied this cut

	    HGeomVector track(
			      cluster->getXLab() - EventVertexX, cluster->getYLab() - EventVertexY,
			      cluster->getZLab() - EventVertexZ); // geometrical track [mm]

	    Double_t trLength = track.length();

	    Double_t  beta = (1e-3 * track.length()) / (TMath::C() * time * 1e-9);
	    Float_t matchedCellsRPC   = cluster->getNMatchedCells(); // matching with
	    Float_t particleCandMatch = firedEcalModules[sector][cell]; // matching with our home-made "veto"

	    // no big cuts
	    hPhotonBeta_allhits->Fill(beta);

	    // energy cuts
	    if(energy > 125)       hPhotonBeta_en125->Fill(beta);

	    // no matching RPC cut
	    if (matchedCellsRPC == 0) hPhotonBeta_noRPC->Fill(beta);

	    // RPC and energy cuts
	    if (matchedCellsRPC == 0 && energy > 125)     hPhotonBeta_noRPC_en125->Fill(beta);

	    // no ParticleCandidate matched
	    if (particleCandMatch == 0 )                  hPhotonBeta_noParCand->Fill(beta);

	    //ParCandMatch + energy cuts
	    if (particleCandMatch == 0 && energy > 125)   hPhotonBeta_noParCand_en125->Fill(beta);

	    // ParCandMatch + RPC cut
	    if (particleCandMatch == 0 && matchedCellsRPC == 0)                   hPhotonBeta_noRPC_noParCand->Fill(beta);

	    // all cuts together
	    if (matchedCellsRPC == 0 && particleCandMatch == 0 && energy > 125)   hPhotonBeta_noRPC_noParCand_en125->Fill(beta);

	    // photons energy histograms
	    hPhotonEnergy->Fill(energy);
	    hPhotonEnergyBeta->Fill(energy, beta);

	    Float_t x = (track.getX()*((energy)/trLength));
	    Float_t y = (track.getY()*((energy)/trLength));
	    Float_t z = (track.getZ()*((energy)/trLength));


	    gamma.SetPxPyPzE(x,y,z,energy);
	    //	    gamma.SetXYZM(x,y,z,0);

	    // use here value which is the best
	    if(matchedCellsRPC == 0 && particleCandMatch == 0 && energy > 125 && beta > 0.95 && beta < 1.1)  photon125.push_back(gamma);

	} // end of ECAL loop

	//------------------------------------------
	// mixingu
	// for GG mixing
	Int_t eventClass = eventmixer.currentEventClass();
	//	Double_t eventClassMult = 0;
	//	eventClassMult += ww->GetBinContent(ww->FindBin(eventClass));
	Double_t eventClassWeight = 1.;
	//	Double_t eventClassWeight = 1./eventClassMult;

	std::vector<TLorentzVector> vep;

	//cout<<"photon.size() : "<<photon.size()<<endl;
	Int_t sizePh = photon125.size();

	for(Int_t j = 0; j < sizePh; j ++){
	    vep.push_back(photon125[j]);
	}
	//	cout<<"size vep: "<<vep.size()<<endl;
	eventmixer.nextEvent();
	eventmixer.addVector(vep,1);
//	std::vector<TLorentzVector> photon50;

	vector< std::pair<TLorentzVector,TLorentzVector> >& pairsVec = eventmixer.getMixedVector();

	Int_t size = pairsVec.size();

//	cout<<" ----------------------  pairSize : "<<size<<endl;
	//	cout<<"size : "<<size<<endl;
	for (Int_t j = 0; j < size; j ++) {
	    //	    if(i==22)cout<<"inside mixing loop"<<endl;
	    pair<TLorentzVector,TLorentzVector>& pair = pairsVec[j];

	    TLorentzVector gamma1 = pair.first;
	    TLorentzVector gamma2 = pair.second;

	    TLorentzVector pairGG = gamma1 + gamma2;

	    Double_t mom   = pairGG.P();
	    Double_t angl = gamma1.Angle(gamma2.Vect())*TMath::RadToDeg();

	    //	    if(angl<10.) continue;
	    //	    if(angl>80.) continue;
	    //	    if(mom>1400.) continue;

	    Double_t energ = gamma1.E() + gamma2.E();
	    Double_t mass  = pairGG.M();

	    Float_t ptGG = pairGG.Pt();
	    Float_t yGG  = pairGG.Rapidity();


	    hmassCB125->Fill(mass);

	    hPtYCB125->Fill(ptGG,yGG);
	    hMassPtCB125->Fill(ptGG,mass);
	    if(angl > 10)
	    {
		hPtYCB125_op10->Fill(ptGG,yGG);
		hmassCB125_op10->Fill(mass);
	    }

	    YBin  = (Int_t)((yGG-ymin)/YBinSize);
	    PtBin = (Int_t)((ptGG-ptmin)/PtBinSize);


	    if(PtBin >= 0 && YBin>=0 && PtBin < ptbins && YBin < ybins) MassPtYCB[PtBin][YBin]->Fill(mass,eventClassWeight);
	    if(angl > 10)
	    {
		if(PtBin >= 0 && YBin>=0 && PtBin < ptbins && YBin < ybins) MassPtYCB_op10[PtBin][YBin]->Fill(mass,eventClassWeight);
	    }
	} // end loop for mixing


	// energy cut 125 MeV
	Int_t sizePh125 = photon125.size();

	for(Int_t k=0;k<(sizePh125-1);k++){ // loop over first gamma
	    for(Int_t j=k+1;j<sizePh125;j++) { // loop over second gamma

		TLorentzVector gamma1 = photon125[k];
		TLorentzVector gamma2 = photon125[j];

		TLorentzVector pi0 = gamma1 + gamma2;

		Double_t angl = gamma1.Angle(gamma2.Vect())*TMath::RadToDeg();

		Double_t mom   = pi0.P();

		Double_t energ = gamma1.E() + gamma2.E();
		Double_t mass  = pi0.M();

		Double_t mt = pi0.Mt();
		Double_t pt = pi0.Pt();

		Double_t y  = pi0.Rapidity();


		hmass125->Fill(mass);
		hPtY125->Fill(pt,y);
		hMassPt125->Fill(pt,mass);

		if(angl > 10){
		    hPtY125_op10->Fill(pt,y);
		    hMassPt125_op10->Fill(pt,mass);
		    hmass125_op10->Fill(pt,mass);
		}
		YBin  = (Int_t)((y-ymin)/YBinSize);
		PtBin = (Int_t)((pt-ptmin)/PtBinSize);


		if(PtBin >= 0 && YBin>=0 && PtBin < ptbins && YBin < ybins) MassPtY[PtBin][YBin]->Fill(mass);
		if(angl > 10){  if(PtBin >= 0 && YBin>=0 && PtBin < ptbins && YBin < ybins) MassPtY_op10[PtBin][YBin]->Fill(mass); }
	    }
	}

    } // End of event loop

    cout << "Finished DST processing" << endl;

    //--------------------------------------------------------------------------------
    // Creating output file and storing results there
    //--------------------------------------------------------------------------------
//    TFile* out = new TFile(outFile.Data(), "RECREATE");
    out->cd();
    out->GetList()->Write();

     //================================================================================================================================================================
    // Remember to write your results to the output file here
    //================================================================================================================================================================

    //--------------------------------------------------------------------------------
    // Closing file and finalization
    //--------------------------------------------------------------------------------
    out->Save();
    out->Close();

    cout << "####################################################" << endl;
    return 0;
}
