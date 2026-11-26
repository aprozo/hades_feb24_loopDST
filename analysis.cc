#include "hades.h"
#include "hloop.h"
#include "hcategory.h"
#include "hcategorymanager.h"
#include "hparticlecand.h"
#include "hparticledef.h"

#include "TString.h"
#include "TROOT.h"
#include "TSystem.h"
#include "TFile.h"
#include "TH1F.h"

#include "LoopDSTs_DiPhoton_feb24_enCorr.cc"   // this one is for standard analysis
//#include "LoopDSTs_DiPhoton_feb24_enCorr_sim.cc"   // this one is for standard analysis
#include <iostream>
using namespace std;




int main(int argc, char **argv)
{
    TROOT Analysis("Analysis","compiled analysis macro");

    // argc is the number of arguments in char* array argv
    // CAUTION: argv[0] contains the progname
    // argc has to be nargs+1
    cout<<argc<<" arguments "<<endl;
    if(argc>1) cout<<"arg1 ="<<argv[1]<<endl;
    if(argc>2) cout<<"arg2 ="<<argv[2]<<endl;
    if(argc>3) cout<<"arg3 ="<<argv[3]<<endl;
//    if(argc>4) cout<<"arg4 ="<<argv[4]<<endl;
//    if(argc>5) cout<<"arg5 ="<<argv[5]<<endl;

    TString number ;
    TString nevts ;
    switch (argc)
    {
//    case 6:       // just inputfile name + nEvents
    case 4:       // just inputfile name + nEvents
        nevts  = argv[3];
	return LoopDSTs_DiPhoton_feb24_enCorr(TString(argv[1]),TString(argv[2]),nevts.Atoi());
//	return LoopDSTs_DiPhoton_apr25(TString(argv[1]),TString(argv[2]),nevts.Atoi());
	break;
    default:
	cerr<<"ERROR: analysis() : WRONG NUMBER OF ARGUMENTS! TString infile="",TString outfile="", nevents=1000"<<endl;

	return 1; // fail
    }
}
