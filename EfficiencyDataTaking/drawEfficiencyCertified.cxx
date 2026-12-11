//
// CMS cumulative recording efficiency and recording efficiency x data certification
// vs delivered luminosity, Run 1 + Run 2 + Run 3 pp, one colour per year
//
//   x = cumulative delivered lumi (stable beams) [fb^-1]
//   solid : cumulative recorded  / cumulative delivered [%]
//   dashed: cumulative certified / cumulative delivered [%]  (= efficiency x data certification)
//
// input: fills_offline_<year>.csv from makeFillsOffline.py    (fill,delivered,recorded,certified in pb^-1, offline lumi)
//    or  fills_certified_<year>.csv from certifyFills.py       (online lumi)
//
// output: efficiencyCertified[_Run1,_Run2,_Run3][_logx].png/pdf  (all years, and one plot per LHC run)
//
// Run:
//   root -l drawEfficiencyCertified.cxx
//   root -l 'drawEfficiencyCertified.cxx("fills_certified_")'     // online lumi on x
//   (needs tdrstyle.C, CMS TDR style)
//
// NB: the first min_lumi = 500 pb^-1 of each year are not drawn (included in the cumulative sums)
// NB: 2010 not included by default, lumi in OMS not reliable for 2010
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

  //---- height proportional to the number of rows
  y2 = std::min(y2, (float) (y1 + 0.052 * nrows));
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


void drawOne(TString years, TString tag, TString prefix, float y_min, float y_max, float x_min_log, float y_min_log, float min_lumi) {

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
    TString filename = prefix + year + ".csv";

    std::ifstream file (filename.Data());
    if (!file.is_open()) {
      std::cout << " missing " << filename << std::endl;
      continue;
    }

    TGraph* gr      = new TGraph();
    TGraph* gr_cert = new TGraph();
    std::string line;
    std::getline(file, line);   // header
    double sum_delivered = 0;
    double sum_recorded = 0;
    double sum_certified = 0;
    while (std::getline(file, line)) {
      int fill;
      double delivered, recorded, certified;
      if (sscanf(line.c_str(), "%d,%lf,%lf,%lf", &fill, &delivered, &recorded, &certified) != 4) continue;
      sum_delivered += delivered;
      sum_recorded  += recorded;
      sum_certified += certified;
      if (sum_delivered <= 0) continue;
      //---- do not draw the first min_lumi [fb^-1] of each year (still included in the cumulative sums)
      if (sum_delivered / 1000. < min_lumi) continue;
      gr     ->SetPoint(gr->GetN(),      sum_delivered / 1000., 100. * sum_recorded  / sum_delivered);
      gr_cert->SetPoint(gr_cert->GetN(), sum_delivered / 1000., 100. * sum_certified / sum_delivered);
    }

    std::cout << " " << year << " : delivered = " << sum_delivered / 1000. << " fb-1, recorded = " << sum_recorded / 1000. << " fb-1, certified = " << sum_certified / 1000. << " fb-1"
              << ", recorded/delivered = " << 100. * sum_recorded / sum_delivered << " %, certified/delivered = " << 100. * sum_certified / sum_delivered << " %, certified/recorded = " << 100. * sum_certified / sum_recorded << " %" << std::endl;

    int color = colors.count(year) ? colors[year] : kBlack;
    for (auto g : {gr, gr_cert}) {
      g->SetLineColor(color);
      g->SetMarkerColor(color);
      g->SetLineWidth(year == "2026" ? 4 : 3);
      graphs.push_back(g);
    }
    gr_cert->SetLineStyle(2);

    TString sqrts = year.Atoi() < 2012 ? "7" : (year.Atoi() < 2014 ? "8" : (year.Atoi() < 2019 ? "13" : "13.6"));
    int run = year.Atoi() < 2014 ? 1 : (year.Atoi() < 2019 ? 2 : 3);
    entries[run].push_back(std::make_pair(gr, year + ", #sqrt{s} = " + sqrts + " TeV"));
    if (sum_delivered / 1000. > x_max) x_max = sum_delivered / 1000.;
  }

  //---- line style legend
  TGraph* gr_style      = new TGraph();
  TGraph* gr_style_cert = new TGraph();
  gr_style     ->SetLineWidth(3);
  gr_style_cert->SetLineWidth(3);
  gr_style_cert->SetLineStyle(2);
  TLegend* leg_style = new TLegend (0.40, 0.855, 0.94, 0.915);
  leg_style->SetNColumns(2);
  leg_style->SetTextSize(0.03);
  leg_style->SetBorderSize(0);
  leg_style->SetFillStyle(0);
  leg_style->AddEntry(gr_style,      "recorded / delivered",  "l");
  leg_style->AddEntry(gr_style_cert, "certified / delivered", "l");

  TLatex* tex = new TLatex ();
  tex->SetNDC();
  tex->SetTextSize(0.045);
  tex->SetTextFont(42);

  //
  // linear scale
  //
  TCanvas* cc = new TCanvas ("cc" + tag, "", 800, 600);
  cc->SetLeftMargin(0.16);
  cc->SetBottomMargin(0.13);
  cc->SetRightMargin(0.05);
  cc->SetTopMargin(0.07);

  TH1F* frame = cc->DrawFrame(0, y_min, x_max > 0 ? 1.1 * x_max : 1, y_max);
  frame->GetXaxis()->SetTitle("Delivered integrated luminosity [fb^{-1}]");
  frame->GetYaxis()->SetTitle("Cumulative efficiency [%]");

  for (auto gr : graphs) {
    gr->Draw(gr->GetN() > 5 ? "L" : "LP");
  }

  //---- legend inside, bottom right (large lumi only for 2018, 2024, 2025): Run 1 + Run 2 | Run 3
  TLegend* leg = makeLegend(entries, {{1, 1}, {2, 1}, {3, 2}}, 0.52, 0.16, 0.95, 0.47, 0.025);
  leg->Draw();
  leg_style->Draw();

  tex->SetTextAlign(11);
  tex->DrawLatex(0.16, 0.945, "#bf{CMS} #it{Online}");
  tex->SetTextAlign(31);
  tex->DrawLatex(0.95, 0.945, "pp collisions");

  TString name = "efficiencyCertified" + tag;
  cc->SaveAs(name + ".pdf");
  cc->SaveAs(name + ".eps");
  //---- png from eps: the direct ROOT png (batch) misplaces superscripts, e.g. fb^{-1}
  gSystem->Exec("gs -q -dSAFER -dEPSCrop -dTextAlphaBits=4 -dGraphicsAlphaBits=4 -r150 -sDEVICE=png16m -o " + name + ".png " + name + ".eps");

  //
  // log scale on x
  //
  TCanvas* cc_log = new TCanvas ("cc_log" + tag, "", 800, 600);
  cc_log->SetLogx();
  cc_log->SetLeftMargin(0.16);
  cc_log->SetBottomMargin(0.13);
  cc_log->SetRightMargin(0.05);
  cc_log->SetTopMargin(0.07);

  TH1F* frame_log = cc_log->DrawFrame(x_min_log, y_min_log, x_max > 0 ? 2 * x_max : 1, y_max);
  frame_log->GetXaxis()->SetTitle("Delivered integrated luminosity [fb^{-1}]");
  frame_log->GetXaxis()->SetNoExponent();
  frame_log->GetYaxis()->SetTitle("Cumulative efficiency [%]");

  for (auto gr : graphs) {
    gr->Draw(gr->GetN() > 5 ? "L" : "LP");
  }
  leg->Draw();
  leg_style->Draw();

  tex->SetTextAlign(11);
  tex->DrawLatex(0.16, 0.945, "#bf{CMS} #it{Online}");
  tex->SetTextAlign(31);
  tex->DrawLatex(0.95, 0.945, "pp collisions");

  cc_log->SaveAs(name + "_logx.pdf");
  cc_log->SaveAs(name + "_logx.eps");
  gSystem->Exec("gs -q -dSAFER -dEPSCrop -dTextAlphaBits=4 -dGraphicsAlphaBits=4 -r150 -sDEVICE=png16m -o " + name + "_logx.png " + name + "_logx.eps");
}


//---- all years together, and one plot per LHC run
void drawEfficiencyCertified(TString prefix = "fills_offline_", float y_min = 70, float y_max = 100, float x_min_log = 0.5, float y_min_log = 50, float min_lumi = 0.5) {
  drawOne("2011,2012,2015,2016,2017,2018,2022,2023,2024,2025,2026", "",      prefix, y_min, y_max, x_min_log, y_min_log, min_lumi);
  drawOne("2011,2012",                                              "_Run1", prefix, y_min, y_max, x_min_log, y_min_log, min_lumi);
  drawOne("2015,2016,2017,2018",                                    "_Run2", prefix, y_min, y_max, x_min_log, y_min_log, min_lumi);
  drawOne("2022,2023,2024,2025,2026",                               "_Run3", prefix, y_min, y_max, x_min_log, y_min_log, min_lumi);
}
