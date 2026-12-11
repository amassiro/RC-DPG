//
// CMS cumulative recording efficiency vs delivered luminosity, Run 1 + Run 2 + Run 3 pp, one curve per year
//
//   x = cumulative delivered lumi (stable beams) [fb^-1]
//   y = cumulative recorded / cumulative delivered (stable beams) [%]
//
// NB: 2010 not included by default, lumi in OMS not reliable for 2010
//
// input: fills_<year><suffix>.csv from splitFills.py or getFills.py  (fill,delivered,recorded in pb^-1)
//
// Run:
//   root -l drawEfficiency.cxx
//   (needs tdrstyle.C, CMS TDR style)
//   root -l 'drawEfficiency.cxx("2022,2023,2024,2025,2026")'     // Run 3 only
//   root -l 'drawEfficiency.cxx("2026", "_test")'
//
// NB: the first min_lumi = 50 pb^-1 of each year are not drawn (included in the cumulative sums)
//

#include "tdrstyle.C"

//---- legend without border (as in the ATLAS plot), one column per group of LHC runs
//     TLegend is filled by rows: transpose to have one group per column
TLegend* makeLegend(std::map<int, std::vector<std::pair<TGraph*, TString> > >& entries, std::map<int, int> run_to_column, float x1, float y1, float x2, float y2, float text_size) {
  std::map<int, std::vector<std::pair<TGraph*, TString> > > columns;
  for (auto& e : entries) {
    for (auto& g : e.second) columns[run_to_column[e.first]].push_back(g);
  }
  unsigned int nrows = 0;
  for (auto& c : columns) nrows = std::max(nrows, (unsigned int) c.second.size());

  TLegend* leg = new TLegend (x1, y1, x2, y2);
  leg->SetNColumns(columns.size());
  leg->SetMargin(0.18);
  leg->SetTextSize(text_size);
  leg->SetBorderSize(0);
  leg->SetFillStyle(0);
  for (unsigned int iRow = 0; iRow < nrows; iRow++) {
    for (auto& c : columns) {
      if (iRow < c.second.size()) leg->AddEntry(c.second.at(iRow).first, c.second.at(iRow).second, "l");
      else                        leg->AddEntry((TObject*) 0, "", "");
    }
  }
  return leg;
}


void drawEfficiency(TString years = "2011,2012,2015,2016,2017,2018,2022,2023,2024,2025,2026", TString suffix = "", float y_min = 88, float y_max = 100, float x_min_log = 0.05, float y_min_log = 50, float min_lumi = 0.05) {

  setTDRStyle();
  gStyle->SetOptStat(0);
  gStyle->SetLabelSize(0.04, "XYZ");
  gStyle->SetTitleSize(0.045, "XYZ");
  gStyle->SetTitleXOffset(1.1);
  gStyle->SetTitleYOffset(1.5);
  gStyle->SetLegendFont(42);

  //---- same colour code as the ATLAS plot: Run 1 orange/red, Run 2 blues, Run 3 greens
  std::map<TString, int> colors = {
    {"2010", TColor::GetColor("#ffd700")}, {"2011", TColor::GetColor("#ff8c00")}, {"2012", TColor::GetColor("#ff3300")},
    {"2015", TColor::GetColor("#6495ed")}, {"2016", TColor::GetColor("#7070f0")}, {"2017", TColor::GetColor("#3333cc")}, {"2018", TColor::GetColor("#000080")},
    {"2022", TColor::GetColor("#6b9b6b")}, {"2023", TColor::GetColor("#006400")}, {"2024", TColor::GetColor("#33cc33")}, {"2025", TColor::GetColor("#a0e8a0")}, {"2026", TColor::GetColor("#00ff00")}
  };

  TObjArray* list_years = years.Tokenize(",");
  std::vector<TGraph*> graphs;
  std::map<int, std::vector<std::pair<TGraph*, TString> > > entries;   // run -> (graph, label)
  float x_max = 0;

  for (int iYear = 0; iYear < list_years->GetEntries(); iYear++) {
    TString year = ((TObjString*) list_years->At(iYear))->GetString();
    TString filename = "fills_" + year + suffix + ".csv";

    std::ifstream file (filename.Data());
    if (!file.is_open()) {
      std::cout << " missing " << filename << std::endl;
      continue;
    }

    TGraph* gr = new TGraph();
    std::string line;
    std::getline(file, line);   // header
    double sum_delivered = 0;
    double sum_recorded = 0;
    int nfills = 0;
    while (std::getline(file, line)) {
      int fill;
      double delivered, recorded;
      if (sscanf(line.c_str(), "%d,%lf,%lf", &fill, &delivered, &recorded) != 3) continue;
      sum_delivered += delivered;
      sum_recorded  += recorded;
      if (sum_delivered <= 0) continue;
      //---- do not draw the first min_lumi [fb^-1] of each year (still included in the cumulative sums)
      if (sum_delivered / 1000. < min_lumi) continue;
      gr->SetPoint(gr->GetN(), sum_delivered / 1000., 100. * sum_recorded / sum_delivered);
      nfills++;
    }

    std::cout << " " << year << " : fills = " << nfills << " delivered = " << sum_delivered / 1000. << " fb-1, recorded = " << sum_recorded / 1000. << " fb-1, efficiency = " << (sum_delivered > 0 ? 100. * sum_recorded / sum_delivered : 0) << " %" << std::endl;

    int color = colors.count(year) ? colors[year] : kBlack;
    gr->SetLineColor(color);
    gr->SetMarkerColor(color);
    gr->SetLineWidth(year == "2026" ? 4 : 3);
    //---- Run 1 dotted, sqrt(s) = 7 / 8 TeV; Run 2 dashed, sqrt(s) = 13 TeV; Run 3 solid, sqrt(s) = 13.6 TeV
    // if (year.Atoi() < 2014)      gr->SetLineStyle(3);
    // else if (year.Atoi() < 2019) gr->SetLineStyle(7);
    graphs.push_back(gr);
    TString sqrts = year.Atoi() < 2012 ? "7" : (year.Atoi() < 2014 ? "8" : (year.Atoi() < 2019 ? "13" : "13.6"));
    int run = year.Atoi() < 2014 ? 1 : (year.Atoi() < 2019 ? 2 : 3);
    entries[run].push_back(std::make_pair(gr, year + ", #sqrt{s} = " + sqrts + " TeV"));
    if (sum_delivered / 1000. > x_max) x_max = sum_delivered / 1000.;
  }

  TLatex* tex = new TLatex ();
  tex->SetNDC();
  tex->SetTextSize(0.045);
  tex->SetTextFont(42);

  //
  // linear scale
  //
  TCanvas* cc = new TCanvas ("cc", "", 800, 600);
  cc->SetLeftMargin(0.16);
  cc->SetBottomMargin(0.13);
  cc->SetRightMargin(0.05);
  cc->SetTopMargin(0.07);

  TH1F* frame = cc->DrawFrame(0, y_min, x_max > 0 ? 1.1 * x_max : 1, y_max);
  frame->GetXaxis()->SetTitle("Delivered integrated luminosity [fb^{-1}]");
  frame->GetYaxis()->SetTitle("Cumulative recording efficiency [%]");

  for (auto gr : graphs) {
    gr->Draw(gr->GetN() > 5 ? "L" : "LP");
  }

  //---- legend inside, on top (efficiency > 95% only at the very beginning of each year)
  TLegend* leg = makeLegend(entries, {{1, 1}, {2, 2}, {3, 3}}, 0.19, 0.61, 0.94, 0.92, 0.028);
  leg->Draw();

  tex->SetTextAlign(11);
  tex->DrawLatex(0.16, 0.945, "#bf{CMS} #it{Online}");
  tex->SetTextAlign(31);
  tex->DrawLatex(0.95, 0.945, "pp collisions");

  cc->SaveAs("efficiency" + suffix + ".pdf");
  cc->SaveAs("efficiency" + suffix + ".eps");
  //---- png from eps: the direct ROOT png (batch) misplaces superscripts, e.g. fb^{-1}
  // cc->SaveAs("efficiency" + suffix + ".png");
  gSystem->Exec("gs -q -dSAFER -dEPSCrop -dTextAlphaBits=4 -dGraphicsAlphaBits=4 -r150 -sDEVICE=png16m -o efficiency" + suffix + ".png efficiency" + suffix + ".eps");

  //
  // log scale on x
  //
  TCanvas* cc_log = new TCanvas ("cc_log", "", 800, 600);
  cc_log->SetLogx();
  cc_log->SetLeftMargin(0.16);
  cc_log->SetBottomMargin(0.13);
  cc_log->SetRightMargin(0.05);
  cc_log->SetTopMargin(0.07);

  TH1F* frame_log = cc_log->DrawFrame(x_min_log, y_min_log, x_max > 0 ? 2 * x_max : 1, y_max);
  frame_log->GetXaxis()->SetTitle("Delivered integrated luminosity [fb^{-1}]");
  frame_log->GetXaxis()->SetNoExponent();
  frame_log->GetYaxis()->SetTitle("Cumulative recording efficiency [%]");

  for (auto gr : graphs) {
    gr->Draw(gr->GetN() > 5 ? "L" : "LP");
  }

  //---- legend inside, bottom right (low efficiency region empty for large lumi): Run 1 + Run 2 | Run 3
  TLegend* leg_log = makeLegend(entries, {{1, 1}, {2, 1}, {3, 2}}, 0.52, 0.16, 0.95, 0.47, 0.025);
  leg_log->Draw();

  tex->SetTextAlign(11);
  tex->DrawLatex(0.16, 0.945, "#bf{CMS} #it{Online}");
  tex->SetTextAlign(31);
  tex->DrawLatex(0.95, 0.945, "pp collisions");

  cc_log->SaveAs("efficiency_logx" + suffix + ".pdf");
  cc_log->SaveAs("efficiency_logx" + suffix + ".eps");
  gSystem->Exec("gs -q -dSAFER -dEPSCrop -dTextAlphaBits=4 -dGraphicsAlphaBits=4 -r150 -sDEVICE=png16m -o efficiency_logx" + suffix + ".png efficiency_logx" + suffix + ".eps");
}
