
#include <iostream>
#include <fstream>


void draw() {
  
  TCanvas* cc = new TCanvas ("cc", "", 800, 600);
  
  //
  // eta = -ln(tan(x/2))
  //
  // pt = p * sin (x)
  //
  // 6800 GeV per beam = 2 * 6800 GeV = 13600 GeV
  //
  //
  // typical range: 165 urad --> 124 urad during a fill
  //                "half crossing angle" --> beam to z-direction
  //                thus the x2 above
  //
  //  https://cds.cern.ch/journal/CERNBulletin/2016/38/News%20Articles/2216373
  //
  
  
  
//   TF1* fa1 = new TF1("fa1","sin(x)/x",0,10);
//   TF1* fa1 = new TF1("met","-log(tan(x/1000000./2))",10,1000);
  TF1* fa1 = new TF1("met","6800. * 2 * (sin(x/1000000.))",1,200);
  fa1->Draw();
  
  fa1->GetXaxis()->SetTitle ("half crossing angle [#murad]");
  fa1->GetYaxis()->SetTitle ("Transverse momentum [GeV]");
  
  cc->SetGrid();
  
  
  
  
}

