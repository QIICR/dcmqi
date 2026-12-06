#ifndef DCMQI_ITK2DICOM_CONVERTER_H
#define DCMQI_ITK2DICOM_CONVERTER_H

// DCMTK includes
#include <dcmtk/dcmfg/fgderimg.h>
#include <dcmtk/dcmfg/fgseg.h>
#include <dcmtk/dcmseg/segdoc.h>
#include <dcmtk/dcmseg/segment.h>
#include <dcmtk/dcmseg/segutils.h>
#include <dcmtk/dcmdata/dcrledrg.h>

// ITK includes
#include <itkImageDuplicator.h>
#include <itkImageRegionConstIterator.h>
#include <itkLabelStatisticsImageFilter.h>
#include <itkBinaryThresholdImageFilter.h>
#include <itkChangeInformationImageFilter.h>
#include <itkImportImageFilter.h>

// DCMQI includes
#include "dcmqi/ConverterBase.h"


using namespace std;

typedef itk::LabelImageToLabelMapFilter<ShortImageType> LabelToLabelMapFilterType;

namespace dcmqi {

  // Forward declaration: the handler overload of itkimage2dcmSegmentation takes
  // this only by reference and the template definition lives in the .cpp, so the
  // full header is not needed here. Callers that want to use the handler overload
  // must include JSONSegmentationMetaInformationHandler.h themselves to construct
  // an instance.
  class JSONSegmentationMetaInformationHandler;

  /**
   * @brief The Itk2DicomConverter class provides methods to convert from itk images to DICOM Segmentation objects.
   */
  class Itk2DicomConverter : public ConverterBase {

  public:

    Itk2DicomConverter();

    /**
     * @brief Converts itk images data into a DICOM Segmentation object.
     *
     * @param dcmDatasets A vector of DICOM datasets with the images that the segmentation is based on.
     * @param segmentations A vector of itk images to be converted.
     * @param metaData A string containing the metadata to be used for the DICOM Segmentation object.
     * @param skipEmptySlices A boolean indicating whether to skip empty slices during the conversion.
     * @param useLabelIDAsSegmentNumber A boolean indicating whether to use input label IDs as segment numbers.
     *        For binary segmentations this only works if the label IDs start at 1 and are
     *        numbered monotonically without gaps; if n labels are not assigned uniquely to
     *        label IDs 1..n in the input, the conversion will fail. For labelmap output
     *        (outputLabelMap=true) any set of unique positive label IDs is allowed, including
     *        gaps, since LABELMAP does not require consecutive segment numbers;
     *        label IDs that are used by more than one input segment make the conversion fail.
     *        The processing order of label IDs is not relevant, i.e. they can occur in any order in the input.
     *        If this is set to false (default), the segment numbers are assigned in the order of the
     *        labels that are being converted, i.e. the first label will receive the Segment
     *        Number 1, the second label will receive the Segment Number 2, etc.
     *        Setting this flag to true is especially useful for track label IDs in the DICOM
     *        result, as done in the tests (e.g. roundtrip testing DICOM -> ITK -> DICOM).
     *        Note that neither the order of frames nor the order of display (Dimension Index Values)
     *        are updated by this flag, compared to the default behavior (false). Of course, the
     *        resulting DICOM object is still valid, dimensions are consistent and lead to meaningful
     *        display.
     * @param referencesGeometryCheck A boolean indicating whether the conversion process should attempt
     *        checking if the geometry of the referenced DICOM images is consistent with the corresponding
     *        slices of the segmentation.
     *        By default, this check is enabled. If disabled, all of the references will be
     *        added in the SharedFunctionalGroupsSequence without any geometry checks.
     * @param doDicomValueChecks A boolean indicating whether to check the values of DICOM attributes
     *       for validity when writing out the segmentation. This aims at the attributes taken over
     *       from the input DICOM images. By default, this is enabled. If disabled, the conversion
     *       will not fail if some of the DICOM attributes have invalid values
     *       (e.g., VR of Patients'Name is violated, wrong value multiplicity, etc.).
     *       However, the resulting DICOM object may not be compliant with the DICOM standard in this case.
     * @param outputLabelMap If true, create a DICOM Labelmap Segmentation object
     *       (SOP Class UID 1.2.840.10008.5.1.4.1.1.66.7) directly
     *       instead of a binary DICOM Segmentation object. Behavioral
     *       differences when set to true:
     *       - Output uses MONOCHROME2 photometric interpretation. Bit depth is
     *         8-bit if the highest segment number to be assigned (the highest
     *         label ID if useLabelIDAsSegmentNumber is true, the total number
     *         of metadata segments otherwise) is <= 255, else 16-bit.
     *       - Frames are organized via a Stack ID / In-Stack Position Number
     *         dimension index instead of Referenced Segment Number / Image
     *         Position (Patient).
     *       - Each pixel value is the segment number of the segment present
     *         at that location. Foreground segment numbers are assigned 1..N
     *         (or taken from labelIDs if useLabelIDAsSegmentNumber is true);
     *         pixel value 0 represents the absence of any foreground segment.
     *       - If any frame contains pixel value 0, pixel value 0 is designated
     *         as the background: a Background segment with Segment Number 0
     *         (Property Type DCM 125040) is added automatically so that every
     *         pixel value is covered by a Segment Sequence item, and Pixel
     *         Padding Value (0028,0120) is set to 0 to mark that segment as
     *         background, as foreseen by Sup 243.
     *       - Segments must not overlap: if two foreground segments map to the
     *         same pixel location with different segment numbers the
     *         conversion fails (NULL is returned).
     * @param skipUnmappedLabels If true, warn and skip labels absent from the metadata.
     * @return A pointer to the resulting DICOM Segmentation object.
     */
    template<class ImageSourceType, std::enable_if_t<std::is_same_v<short, typename ImageSourceType::PixelType>, bool> = 0>
    static DcmDataset* itkimage2dcmSegmentation(vector<DcmItem*> dcmDatasets,
                          vector<itk::SmartPointer<const ImageSourceType>> segmentations,
                          const string &metaData,
                          bool skipEmptySlices=true,
                          bool useLabelIDAsSegmentNumber=false,
                          bool referencesGeometryCheck=true,
                          bool doDicomValueChecks=true,
                          bool outputLabelMap=false,
                          bool skipUnmappedLabels=false);

    /**
     * @brief In-memory metadata overload of itkimage2dcmSegmentation.
     *
     * Accepts a fully-populated JSONSegmentationMetaInformationHandler instead
     * of a JSON string. This is the core implementation; the string overload
     * is a thin wrapper that parses its JSON argument into a handler and
     * delegates here. Use this overload when the metadata is already held
     * programmatically and serialising it just to re-parse would be wasteful
     * or lossy.
     *
     * Parameter semantics are identical to the string overload.
     */
    template<class ImageSourceType, std::enable_if_t<std::is_same_v<short, typename ImageSourceType::PixelType>, bool> = 0>
    static DcmDataset* itkimage2dcmSegmentation(vector<DcmItem*> dcmDatasets,
                          vector<itk::SmartPointer<const ImageSourceType>> segmentations,
                          JSONSegmentationMetaInformationHandler& metaInfo,
                          bool skipEmptySlices=true,
                          bool useLabelIDAsSegmentNumber=false,
                          bool referencesGeometryCheck=true,
                          bool doDicomValueChecks=true,
                          bool outputLabelMap=false,
                          bool skipUnmappedLabels=false);

  protected:

    /** This method takes an existing DICOM segmentation dataset and a mapping from
     *  (existing) segment number to new segment number (i.e. original label ID).
     *  Therefore it will go through all frames in the dataset, and for each frame
     *  maps Referenced Segment Number to the new value.
     *  Afterwards, it goes trough the Segment Sequence, arranging Segment (i.e. items)
     *  so that the  first Segment has the number 1, second number 2, and so on.
     *  There is no reordering of frames, i.e. only the meta data is adapted.
     *  @param  dset DICOM dataset to be modified, must be a DICOM Segmentation object
     *  @param  segNum2Label mapping from segment number (old) to label ID (new)
     *  @return true if successful, false otherwise
     */
    static bool mapLabelIDsToSegmentNumbers(DcmDataset* dset, map<Uint16, Uint16> segNum2Label);

    /** Check whether labels (values in given map) are unique and monotonically increasing by 1
     *  @param  segNum2Label mapping from segment number (old) to label ID (new)
     *  @return true if successful, false otherwise
     */
    static bool checkLabelNumbering(const map<Uint16, Uint16>& segNum2Label);

  };

}

#endif //DCMQI_ITK2DICOM_CONVERTER_H
