//
// delivered and recorded luminosity (stable beams) per LHC fill vs fill number, one colour per year
//
// input: fills_<year><suffix>.csv  (fill,delivered,recorded[,certified] in pb^-1)
//
// Run:
//   root -l drawLumiVsFill.cxx
//   root -l 'drawLumiVsFill.cxx("2022,2023,2024,2025,2026")'
//   (needs tdrstyle.C, CMS TDR style)
//

#include "tdrstyle.C"

void drawLumiVsFill(TString years = "2011,2012,2015,2016,2017,2018,2022,2023,2024,2025,2026", TString prefix = "fills_") {

  setTDRStyle();
  gStyle->SetOptStat(0);
  gStyle->SetLabelSize(0.04, "XYZ");
  gStyle->SetTitleSize(0.045, "XYZ");
  gStyle->SetTitleXOffset(1.1);
  gStyle->SetTitleYOffset(1.4);
  gStyle->SetLegendFont(42);

  //---- same colour code as the ATLAS plot: Run 1 orange/red, Run 2 blues, Run 3 greens
  std::map<TString, int> colors = {
    {"2010", TColor::GetColor("#ffd700")}, {"2011", TColor::GetColor("#ff8c00")}, {"2012", TColor::GetColor("#ff3300")},
    {"2015", TColor::GetColor("#6495ed")}, {"2016", TColor::GetColor("#7070f0")}, {"2017", TColor::GetColor("#3333cc")}, {"2018", TColor::GetColor("#000080")},
    {"2022", TColor::GetColor("#6b9b6b")}, {"2023", TColor::GetColor("#006400")}, {"2024", TColor::GetColor("#33cc33")}, {"2025", TColor::GetColor("#a0e8a0")}, {"2026", TColor::GetColor("#00ff00")}
  };

  TObjArray* list_years = years.Tokenize(",");
  std::vector<TGraph*> graphs_delivered;
  std::vector<TGraph*> graphs_recorded;
  float fill_min = 1e9;
  float fill_max = 0;
  float lumi_max = 0;

  TLegend* leg = new TLegend (0.19, 0.62, 0.60, 0.91);
  leg->SetNColumns(2);
  leg->SetTextSize(0.03);
  leg->SetBorderSize(0);
  leg->SetFillStyle(0);

  for (int iYear = 0; iYear < list_years->GetEntries(); iYear++) {
    TString year = ((TObjString*) list_years->At(iYear))->GetString();
    std::ifstream file ((prefix + year + ".csv").Data());
    if (!file.is_open()) {
      std::cout << " missing " << prefix + year + ".csv" << std::endl;
      continue;
    }

    TGraph* gr_delivered = new TGraph();
    TGraph* gr_recorded  = new TGraph();
    std::string line;
    std::getline(file, line);   // header
    while (std::getline(file, line)) {
      int fill;
      double delivered, recorded;
      if (sscanf(line.c_str(), "%d,%lf,%lf", &fill, &delivered, &recorded) < 3) continue;
      gr_delivered->SetPoint(gr_delivered->GetN(), fill, delivered);
      gr_recorded ->SetPoint(gr_recorded->GetN(),  fill, recorded);
      fill_min = std::min(fill_min, (float) fill);
      fill_max = std::max(fill_max, (float) fill);
      lumi_max = std::max(lumi_max, (float) delivered);
    }

    int color = colors.count(year) ? colors[year] : kBlack;
    gr_delivered->SetMarkerColor(color);
    gr_delivered->SetMarkerStyle(24);
    gr_delivered->SetMarkerSize(0.6);
    gr_recorded->SetMarkerColor(color);
    gr_recorded->SetMarkerStyle(20);
    gr_recorded->SetMarkerSize(0.6);
    graphs_delivered.push_back(gr_delivered);
    graphs_recorded.push_back(gr_recorded);

    TString sqrts = year.Atoi() < 2012 ? "7" : (year.Atoi() < 2014 ? "8" : (year.Atoi() < 2019 ? "13" : "13.6"));
    leg->AddEntry(gr_recorded, year + ", #sqrt{s} = " + sqrts + " TeV", "p");
  }

  //---- marker style legend
  TGraph* gr_style_delivered = new TGraph();
  TGraph* gr_style_recorded  = new TGraph();
  gr_style_delivered->SetMarkerStyle(24);
  gr_style_recorded ->SetMarkerStyle(20);
  TLegend* leg_style = new TLegend (0.62, 0.81, 0.94, 0.91);
  leg_style->SetTextSize(0.03);
  leg_style->SetBorderSize(0);
  leg_style->SetFillStyle(0);
  leg_style->AddEntry(gr_style_delivered, "delivered", "p");
  leg_style->AddEntry(gr_style_recorded,  "recorded",  "p");

  TCanvas* cc = new TCanvas ("cc", "", 1000, 600);
  cc->SetLeftMargin(0.13);
  cc->SetBottomMargin(0.13);
  cc->SetRightMargin(0.04);
  cc->SetTopMargin(0.07);

  TH1F* frame = cc->DrawFrame(fill_min - 100, 0, fill_max + 100, 1.6 * lumi_max);
  frame->GetXaxis()->SetTitle("LHC fill number");
  frame->GetYaxis()->SetTitle("Integrated luminosity per fill [pb^{-1}]");
  frame->GetXaxis()->SetNdivisions(510);

  for (unsigned int i = 0; i < graphs_delivered.size(); i++) {
    graphs_delivered.at(i)->Draw("P");
    graphs_recorded.at(i)->Draw("P");
  }
  leg->Draw();
  leg_style->Draw();

  TLatex* tex = new TLatex ();
  tex->SetNDC();
  tex->SetTextSize(0.045);
  tex->SetTextFont(42);
  tex->SetTextAlign(11);
  tex->DrawLatex(0.13, 0.945, "#bf{CMS} #it{Online}");
  tex->SetTextAlign(31);
  tex->DrawLatex(0.96, 0.945, "pp collisions, stable beams");

  cc->SaveAs("lumiVsFill.pdf");
  cc->SaveAs("lumiVsFill.eps");
  //---- png from eps: the direct ROOT png (batch) misplaces superscripts, e.g. pb^{-1}
  gSystem->Exec("gs -q -dSAFER -dEPSCrop -dTextAlphaBits=4 -dGraphicsAlphaBits=4 -r150 -sDEVICE=png16m -o lumiVsFill.png lumiVsFill.eps");
}
