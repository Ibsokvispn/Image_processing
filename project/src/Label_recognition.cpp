//
// Created by vnithian on 28/12/25.
//

#include "Label_recognition.h"
/*Test code on the main :
#include "Label_recognition.h"
int main() {
    //chemin à modifier en fonction de où le make est build
    //ici make build dans le dossier build
    //si chemin à modifier, modifier aussi dans la fonction traitement (ligne 24, chemin pour les icones)
    Mat img_a_traiter=imread("../extract_bd/00601.png");
    Label_recognition reL=Label_recognition(img_a_traiter);
    reL.association();
    reL.afficheDescription();
    return 0;
}
 */
map<float,string> Label_recognition::treatment(string type) {
    /* Detects icons in the input image using template matching.
    * Depending on the given type ("name" or "size"), this function searches
    * for the corresponding set of icon templates in the image.
    *  For each detected icon whose matching score exceeds a threshold,
    * the function stores the vertical center position (y-coordinate)
    * associated with the icon name.
     */
    map<float,string> icones_founded;
    double score_threshold = 0.6;
    // training database threshold: double score_threshold = 0.67;
    Mat results,debug;
    debug=img.clone();
    std::list<std::string>::const_iterator i;
    std::list<std::string>::const_iterator fin;
    // Select the list of icons depending on the type
    if(type=="size") {
        i=icones_size.begin();
        fin=icones_size.end();
    }
    else {
        i=icones_name.begin();
        fin=icones_name.end();
    }
    for(i; i !=fin; ++i) {
        Mat imgGray,tplGray,imgBin,tplBin;
        string name=i->c_str();
        Mat icone=imread("../icones/"+name+".png");
        // Check image loading
        if (img.empty()||icone.empty()) {
            cout << "Erreur : impossible de charger l'image !" << endl;
            return icones_founded;
        }
        // Template matching method
        int method = TM_CCOEFF_NORMED;
        // Convert images to grayscale
        cvtColor(img, imgGray, COLOR_BGR2GRAY);
        cvtColor(icone, tplGray, COLOR_BGR2GRAY);
        // Normalize contrast using CLAHE
        Ptr<CLAHE> clahe = createCLAHE(2.5, Size(8,8));
        clahe->apply(imgGray, imgGray);
        clahe->apply(tplGray, tplGray);
        normalize(imgGray, imgGray, 0, 255, NORM_MINMAX);
        normalize(tplGray, tplGray, 0, 255, NORM_MINMAX);
        // Invert colors if background polarity is different
        if (mean(imgGray)[0] > mean(tplGray)[0]) {
            bitwise_not(imgGray, imgGray);
            bitwise_not(tplGray, tplGray);
        }
        // Apply slight blur to reduce noise
        GaussianBlur(imgGray, imgGray, Size(3,3), 0);
        GaussianBlur(tplGray, tplGray, Size(3,3), 0);
        results.create(imgGray.rows - tplGray.rows + 1, imgGray.cols - tplGray.cols + 1, CV_32FC1);
        // Perform template matching
        matchTemplate(imgGray, tplGray, results, method);
        while(true) {
            double minVal, maxVal;
            Point minLoc, maxLoc;
            minMaxLoc(results, &minVal, &maxVal, &minLoc, &maxLoc);
            // Stop if similarity score is below threshold (avoid false positives)
            if(maxVal < score_threshold) break;
            // Ignore detections outside the region of interest
            if(maxLoc.x < x_min||maxLoc.x > x_max || maxLoc.y < y_min || maxLoc.y > y_max) {
                results.at<float>(maxLoc.y, maxLoc.x) = 0;
                continue;
            }
            // Create bounding box around detection
            Rect rect(maxLoc.x, maxLoc.y, icone.cols, icone.rows);
            // Compute vertical center for sorting
            float center_y = rect.y + rect.height / 2;
            icones_founded.insert({center_y, name});
            rectangle(debug, rect, Scalar(0, 255, 0), 2);

            // Masquer la zone détectée pour éviter doublons
            int x0 = max(0, maxLoc.x - icone.cols/2);
            int y0 = max(0, maxLoc.y - icone.rows/2);
            int x1 = min(results.cols, maxLoc.x + icone.cols/2);
            int y1 = min(results.rows, maxLoc.y + icone.rows/2);
            results(Range(y0, y1), Range(x0, x1)) = Scalar(0);
        }
        }
    return icones_founded;
}

// Associate each size label with its corresponding icon
// Handles cases where some icons have sizes and others do not
void Label_recognition::association() {
    /* Associates size labels with their corresponding name icons.
    * It links detected size icons to detected name icons
    * based on their vertical positions in the image
    */
    detected_icons_name_by_y=treatment("name");
    // Safety check: too many size detections
    map<float,string>icones_founded_size=treatment("size");
    if(icones_founded_size.size()>7) {
        return;
    }
    map<float, string>::iterator it;
    int counter=0;
    for (auto i :icones_founded_size) {
        for (auto it = detected_icons_name_by_y.begin(); it != detected_icons_name_by_y.end(); ++it){
            auto pro=next(it);
            // If size is below the last icon
            if(pro==detected_icons_name_by_y.end()&&i.second!="") {
                detected_labels[counter]=i.second;
            }
            // If the size y-coordinate is between two icon y-coordinates,
            // associate the size with the icon above it
            // Note: y = 0 is the top-left corner (y increases downward)
            else if (it->first<=i.first&&i.first<=pro->first) {
                detected_labels[counter]=i.second;
                break;
            }
        }
        counter++;
    }
}

// Print detected labels and sizes to the terminal
void Label_recognition::printDescription() {
    /*This function prints each detected label name and, if available,
    * its corresponding size label in a readable format.
    */
    int counter=0;
    for(map<float,string>::iterator it=detected_icons_name_by_y.begin();it!=detected_icons_name_by_y.end();it++) {
        cout<<"label "<<it->second<<"\n";
        if( detected_labels[counter]!="") {
            cout<<"size "<<detected_labels[counter]<<"\n";
        }
        counter++;
        cout<<"\n";
    }
}
// Get detected sizes
vector<string> Label_recognition::getSize() {
    //Returns the list of detected size labels
    return  detected_labels;
}

// Get detected label names
vector<string> Label_recognition::getLabel() {
    //Returns the list of detected label names
    vector<string> labels;
    for(map<float,string>::iterator it=detected_icons_name_by_y.begin();it!=detected_icons_name_by_y.end();it++) {
        labels.push_back(it->second);
    }
    return labels;
}