#include <fstream>

#include "opencv2/imgproc.hpp"
#include "opencv2/highgui.hpp"
#include<iostream>

using namespace cv;
using namespace std;

#include "binary_code.hpp"
#include "warpping.hpp"
#include "Label_recognition.h"
#include <filesystem>
#include "retriveSymbol.h"
//Deletes all files and subdirectories inside a given directory.
void delete_dir_content(const fs::path& dir_path) {
    for (auto& path: fs::directory_iterator(dir_path)) {
        fs::remove_all(path);
    }
}

int main (void) {
    /* This main program:
     *  - Prepares working directories
     *  - Performs image warping using a cross template
     *  - Applies binarization and dilation
     *  - Detects form outlines
     *  - Recognizes labels and sizes using template matching
     *  - Extracts symbols from each cell
     *  - Saves results (images + metadata) to output files
     */

    // Base working director
    // Change this path according to the database path
    string folder="../donnees_finale/donnees";
    // Input and intermediate folders
    string input_folder = folder;
    string output_folder = folder+"/cross_detection";
    // Template used for image warping
    string wrapp_folder = folder+"/wrapped";
    string template_path = "../cross_template/Cross_template.png";
    // Folder for binarized and dilated images
    string writer_page=folder+"/writer_page_ID/";
    // Create output directories (clean if already existing)
    fs::create_directories(output_folder);
    delete_dir_content(output_folder);

    fs::create_directories(wrapp_folder);
    delete_dir_content(wrapp_folder);
    // Perform image warping using the cross template
    int succes=warpping(input_folder, template_path, output_folder, wrapp_folder);
    // Final result directory
    string output="../resultat/";
    fs::create_directories(output);
    // Continue only if warping was successful
    if(succes==EXIT_SUCCESS) {
        fs::create_directories(writer_page);
        delete_dir_content(writer_page);

        // Apply binarization and dilation to all wrapped images
        binarize_dilation_all(wrapp_folder,writer_page);
        // Detect form outlines and retrieve form identifiers
        vector<string>forms=detect_outlines_all(writer_page);
        // Collect wrapped image files
        vector<fs::path> wrapped_files;
        for (const auto& e : fs::directory_iterator(wrapp_folder)) {
            if (e.is_regular_file() && e.path().extension() == ".png") {
                wrapped_files.push_back(e.path());
            }
        }
        // Sort files by filename
        sort(wrapped_files.begin(), wrapped_files.end());

        // Process each form/image pair
        for (size_t c = 0; c < min(wrapped_files.size(), forms.size()); c++){
                string form=forms[c];
                string scripter=form.substr(0,3);
                string page=form.substr(3,2);
                // Load wrapped image
                Mat img_a_traiter=imread(wrapped_files[c].string());
                if (img_a_traiter.empty()) {
                    cerr << "Erreur : impossible de charger l'image " << wrapped_files[c].string() << endl;
                    continue;  // go to the next form
                }
                // Label and size recognition
                Label_recognition reL=Label_recognition(img_a_traiter);
                reL.association();
                vector<string> labels=reL.getLabel();
                vector<string>sizes=reL.getSize();
                // Symbol extraction
                retriveSymbol retrieve;
                vector<Mat> images=retrieve.retriveSymbolFrom(img_a_traiter).first;
                string description;
                int index=0;
                // Safety check on detected labels and sizes
                if (labels.size()!=7||sizes.size()>7) {
                    cerr << "Doublons détectés des icônes/tailles dans le fichier : "<<wrapped_files[c].string() << endl;
                    continue;
                }
                // Iterate through form grid (7 rows × 5 columns)
                for (int row=1;row<=7;row++) {
                    for (int column=2;column<=6;column++) {
                        if (index >= images.size()) {
                            cout << wrapped_files[c].string() << " -> images.size() = " << images.size() << endl;
                            break;
                        }
                        int label_index = row - 1;
                        ofstream outputFile;
                        // Build description metadata
                        description="#projet TIV 2025-2026 groupe A BEUST_GRANGER_MERCIER_NITHIANANTHAM \n";
                        description+="label "+labels[label_index]+" \n";
                        description+="form "+form+"\n";
                        description+="scripter "+scripter+"\n";
                        description+="page "+page+"\n";
                        description+="row "+to_string(row)+"\n";
                        description+="column "+to_string(column)+"\n";
                        if(sizes[label_index]!="") {
                            description+="size "+sizes[label_index]+"\n";
                        }
                        // Output file naming
                        string file_name=labels[label_index]+"_"+scripter+"_"+page+"_"+to_string(row)+"_"+to_string(column);
                        // Write metadata to text file
                        outputFile.open (output+file_name+".txt", std::ios_base::app);
                        outputFile << description;
                        outputFile.close();
                        // Save extracted symbol image
                        imwrite(output+file_name+".png", images[index]);
                        description="";
                        index++;
                    }
                }
        }
    }

    return 0;
}
