# Images and videos computing : Project

**Short description**

This repository contains an image processing project conducted as part of the Image Processing course in the 2nd year of the Computer Science program at INSA Rennes. 
The project was developed collaboratively by a team of four students : BEUST Léna, GRANGER Anaïs, NITHIANANTHAM Visaki and myself.
The objective of this work is to design and implement methods for the extraction, identification, and structured annotation of hand-drawn pictograms from scanned forms.


## Objectives
This project aims to create an application capable of identifying objects in images. The objects to be recognized are pictograms drawn by hand by people in charge of managing emergency services during large-scale operations. The pictograms are gathered in forms, which are scanned. Each form contains 22 sheets, and each gathers 35 drawings refering to 14 kinds of pictograms.
The main goal is to extract the pictograms and, for each, create two files : 
- the snippet of the pictograme -> .png file
- the informations about the pictograme : its associated label, its size, its scripter, its identifier and the number of the page in the form. There are 14 labels (e.g. fire, road, warning...) and 3 differents sizes (small, medium, large) -> .txt file

## Prerequisites 

This project was developed and tested on Linux (Ubuntu 20.04 / 22.04). It should also build on other Unix-like systems (macOS) and Windows with the appropriate toolchain. Below are detailed requirements and step-by-step instructions to install dependencies, build, run and troubleshoot the project.

### Required software and versions 
- Operating system: Linux (Ubuntu 20.04/22.04 recommended)
- Build system: CMake >= 3.14 
- Compiler: A C++ compiler with C++17 support (e.g., GCC >= 7 or Clang >= 7). For best compatibility, use GCC 9+ or Clang 10+.
- OpenCV: OpenCV >= 3.4 , the project requires OpenCV for image I/O and processing functions.

### Building the project 
1. Open a terminal and go to the project `project` directory:

```bash
cd project
```

2. Create a build directory and generate the build system (Release or Debug):

```bash
mkdir build
cmake .
```

3. Build the executable:

```bash
make 
```

4. The produced binary is `Projet_OpenCV_CMake` and will be located in the `project` directory.


### Running the program
- By default `main.cpp` expects the input images to be in `../donnees_finale/donnees` (relative to the `project/build` folder) and will write intermediate and final results into `../donnees_finale/donnees/cross_detection`, `../wrapped`, and `../resultat` (relative to the `project/build` folder).
- To run (from `project/build`):

```bash
cd build
../Projet_OpenCV_CMake
```

- If you want to use a different dataset location, either:
  - modify the `folder` variable in `src/main.cpp` and recompile, or
  - run the program from a different working directory so that the relative paths point to your data directories.

### Expected folder structure for a full run
- `project/donnees_finale/donnees` — input scanned images (PNG).
- `project/cross_template/Cross_template.png` — template image used for warping (already included in the repo).
- After running, results will appear in `project/resultat/` and intermediate folders under `donnees_finale`.
- To inspect intermediate images, look into `donnees_finale/donnees/writer_page_ID/` and `donnees_finale/donnees/wrapped/` for preprocessing outputs.


## Used methods
Differents essentials steps are requiered to achieve this project. The main ones are the following :
1. Warping : The sheet aren't supposed to be perfectly scanned. We assumed that we have to redress them.
2. Detection of the code of the sheet : Each sheet contains a zone that refers to the identifier of the sheet, coded in binary. This zone has to be detected, analyzed and converted.
3. Detection of the label : In the left side of each sheet, the label of the associated drawings can be found.
4. Detection of the size : Just as the label, the size of the pictograms has to be recognize.
5. Extraction of the drawings : Finally, the hand drawn pictograms are extrated.
6. Construction of the .png and .txt files for each drawing.

### Warping
The sheet contains two crosses each, if it was well scan. To redress the images, we choose to detect them and rotate the sheet. Indeed, the main concern about the scanned forms is that they are lightly rotated. 

With the function *matchTemplate* from OpenCV, the two crosses are detected and we can create a line between them. A target line, from a perfect scanned sheet, is useful to calculate the angle between these two lines. The sheet is rotated according this specific angle. 

To enhance the search and detection of the cross, we restrain the area of searching to the two corner, where the crosses are expected to be. They are in the right upper and the left down corners. The methods acts like a mask to ignore the useless parts of the sheet.

		┌────────────────────────────┐
		│ ✗✗✗✗✗     ✗✗✗✗✗   ✓✓✓✓✓    │ 
		│ ✗✗✗✗✗     ✗✗✗✗✗   ✓✓✓✓✓    │
		│ ✗✗✗✗✗     ✗✗✗✗✗   ✓✓✓✓✓    │
		│                            │
		│ ✗✗✗✗✗    ✗✗✗✗✗    ✗✗✗✗     │ 
		│ ✗✗✗✗✗   ✗✗✗✗✗     ✗✗✗✗     │
		│                            │
		│ ✓✓✓✓✓    ✗✗✗✗✗   ✗✗✗✗✗     │
		│ ✓✓✓✓✓    ✗✗✗✗✗   ✗✗✗✗✗     │
		│ ✓✓✓✓✓    ✗✗✗✗✗   ✗✗✗✗✗     │
		└────────────────────────────┘
		✗ : ignored area
		✓ : searched area

Sometimes, only one cross is detected. In that case, we adapt the rotation using the center and the wanted angle with the target line.

This step of the projet take the unchanged images of the scanned sheet as entries and return the redresses images, less each last sheet of the forms. Indeed, a form contains 21 sheets with the hand drawn pictograms and a last one that we don't have to analyse.


### Detection of the binary sheet code
The binary_code class is  responsible for extracting the binary sheet code from each file.

#### Preprocessing
The input image is first converted to grayscale, resized to a fixed resolution, and binarized using a high threshold in order to isolate the binary pattern. 
A dilation is then applied to reinforce the signal and reduce small gaps or noise that could affect later processing.

#### Contour detection and region extraction
Edges are detected using the Canny operator, followed by contour extraction. 
Among all detected contours, the algorithm selects the most relevant candidate based on geometric constraints:
- a large bounding area,
- a high width-to-height ratio, corresponding to the elongated shape of the binary code region.

The selected bounding box is then used to crop the image to the area containing the binary code only.

#### 1D signal projection and binarization
To simplify the analysis, the cropped region is projected onto a single horizontal axis. 
For each column, the median pixel intensity is computed, producing a 1D signal that is robust to noise. 
This signal is then binarized, creating a sequence of black and white values corresponding to the binary pattern.

##### Run-length analysis and normalization
The binary sequence is converted into a run-length representation, where consecutive identical values are grouped. 
Since the physical width of each bit may vary slightly across images, the run lengths are normalized using an estimated unit width. 
This step ensures that the extracted code is invariant to scale variations and scanning imperfections.

##### Binary code reconstruction
After normalization, the run-length sequence is transformed back into a clean binary sequence. 
Leading zeros are discarded, and the remaining bits are interpreted as a binary number. 
This value is finally converted into a zero-padded string, which uniquely identifies the sheet.

This approach provides a robust and fully automatic way to recover sheet identifiers, even in the presence of noise, small deformations, or variations in scanning quality.


### Recognition of labels (size) and icons
The Label_recognition class is responsible for automatically recognize the labels/icons from an input image.

#### Preprocessing 
To make box detection easier, the image is simplified in several steps :
- convert images to grayscale
- Normalize contrast using CLAHE
- Invert colors if background polarity is different
- Apply slight blur to reduce noise 

#### Template Matching
Each icon is detected using template matching (`TM_CCOEFF_NORMED`). 
For each detected icon whose matching score exceeds a threshold (score_threshold), the function stores the vertical center position (y-coordinate) associated with the icon name.
The score_threshold for the training database is 0.67 and for the test database is 0.6. The value is adjusted to optimize detection performance and limit false positives.

#### Label–Size Association
Detected size labels are associated with detected icon names based on their relative vertical positions in the image.
A size label is assigned to the closest icon located above it. This strategy allows the system to handle cases where some icons do not have associated size labels.

#### Output
The final output consists of:
- A list of detected icon names
- The corresponding size labels when available

These results can be printed to the terminal by calling the function printDescription().

### Extract Drawing 
The retriveSymbol class is responsible for automatically detecting and extracting drawings from an input image.
Its role in the global project is to locate the square boxes containing drawings, extract each drawing individually, and return them in a clean and ordered form so they can later be classified by icon type.

#### Preprocessing
To make box detection easier, the image is simplified in several steps :
- Blue color removal
  The image is converted to HSV color space and blue areas are removed. 
  This step removes the drawings themselves, which may overlap the box borders, allowing clearer detection of the boxes.
- Grayscale conversion 
  The cleaned image is converted to grayscale.
- Noise reduction 
  A Gaussian blur is applied to reduce noise and small artifacts.
- Edge detection 
  Canny edge detection is used to highlight the contours of the boxes.
- Morphological operations 
  Dilation and morphological closing are applied to strengthen and close the box contours, producing well-defined shapes.
#### Square Detection
The `detect_squares()` method analyzes the processed image to find valid boxes :
- Contours are detected using `findContours`
- Each contour is filtered using the following criteria:
    - Area must be large enough to be a box
    - Area must not be too large**, otherwise it is considered a text zone and the image is marked invalid
    - The contour must have 4 vertices
    - The width/height ratio must be close to 1 (square-like shape)
      Invalid or irrelevant shapes are discarded.
#### Drawing Extraction
For each valid square :
- A bounding rectangle is computed
- A small margin is removed to avoid capturing the box borders
- The region of interest is extracted
- Each extracted drawing is stored along with its position
#### Sorting
Extracted drawings are sorted :
1. From top to bottom (Y coordinate)
2. From left to right (X coordinate)


## Performances results

The performances of our algorithms were evaluated both quantitatively and qualitatively on two datasets: the initial database used during development and a reduced final database used for validation.

### Initial data base
The initial database contains 806 scanned sheets, among which 770 contain hand-drawn pictograms and are relevant for processing. 
Each valid sheet includes 35 drawings, leading to a total of 26 950 expected pictograms.

The warping step shows excellent robustness: out of the 806 processed images, 805 are correctly redressed, corresponding to an error rate of only **0.12%**. 
Binary code analysis is more challenging, with **747 correct identifications out of 806**, resulting in an error rate of **7.32%**. 
Drawing recognition achieves very strong results, with **3080 drawings correctly recognized** and an error rate close to **0%**. 
Finally, the extraction step leads to **26 663 extracted drawings** for **26 950 expected**, corresponding to an error rate of **1.07%**.

### Final data base
The final database is composed of 12 scanned sheets, used to validate the full pipeline after parameter tuning. All **12 images are correctly warped**, leading to **0.00% error**. 
Binary code analysis also reaches **100% accuracy**, with all 12 codes correctly decoded. 
Thanks to a revision of the recognition thresholds, drawing recognition achieves **100% correct identification** on this dataset. 
However, drawing extraction remains the most sensitive step: **385 drawings are extracted out of 420 expected**, corresponding to an error rate of **8.33%**. 

Overall, these results demonstrate the robustness of the warping, code analysis, and recognition stages, while identifying drawing extraction as the primary axis for future improvements.


## Authors & acknowledgements

- Project made by BEUST Léna, GRANGER Anaïs, MERCIER Justin and NITHIANANTHAM Visaki 
- This project was supervised by BABEL Marie and PRESSIGOUT Muriel, under the Image and video processing course at the Computer Science department of INSA Rennes.






