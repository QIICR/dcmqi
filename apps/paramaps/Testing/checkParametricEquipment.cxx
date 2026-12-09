#include "dcmqi/ParaMapConverter.h"
#include "dcmqi/QIICRConstants.h"

#include <dcmtk/dcmdata/dcuid.h>

#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>

static bool equals(DcmItem &dataset, const DcmTagKey &tag, const char *expected)
{
  OFString value;
  if (dataset.findAndGetOFString(tag, value).bad() || value != expected) {
    std::cerr << "Expected " << expected << " at " << tag << ", got " << value << std::endl;
    return false;
  }
  return true;
}

int main(int argc, char **argv)
{
  if (argc != 2)
    return 1;

  std::ifstream metadataFile(argv[1]);
  std::stringstream metadata;
  metadata << metadataFile.rdbuf();

  auto image = FloatImageType::New();
  FloatImageType::SizeType size;
  size.Fill(3);
  image->SetRegions(size);
  image->Allocate();
  image->FillBuffer(3.0f);
  image->SetPixel({{0, 0, 0}}, 2.0f);

  DcmDataset source;
  source.putAndInsertString(DCM_Manufacturer, "Source Manufacturer");
  source.putAndInsertString(DCM_ManufacturerModelName, "Source Model");
  source.putAndInsertString(DCM_DeviceSerialNumber, "Source Serial");
  source.putAndInsertString(DCM_SoftwareVersions, "Source Version");
  source.putAndInsertString(DCM_PatientID, "Synthetic-Patient");
  source.putAndInsertString(DCM_SOPClassUID, UID_MRImageStorage);
  source.putAndInsertString(DCM_SOPInstanceUID, "2.25.111");
  source.putAndInsertString(DCM_StudyInstanceUID, "2.25.222");
  source.putAndInsertString(DCM_SeriesInstanceUID, "2.25.333");
  source.putAndInsertString(DCM_FrameOfReferenceUID, "2.25.444");

  const std::vector<DcmItem*> cases[] = {{}, {&source}};
  for (const auto &inputs : cases) {
    std::unique_ptr<DcmDataset> result(
      dcmqi::ParaMapConverter::itkimage2paramap(image, inputs, metadata.str(), false));
    if (!result ||
        !equals(*result, DCM_Manufacturer, QIICR_MANUFACTURER) ||
        !equals(*result, DCM_ManufacturerModelName, QIICR_MANUFACTURER_MODEL_NAME) ||
        !equals(*result, DCM_DeviceSerialNumber, QIICR_DEVICE_SERIAL_NUMBER) ||
        !equals(*result, DCM_SoftwareVersions, QIICR_SOFTWARE_VERSIONS))
      return 1;

    if (!inputs.empty() &&
        (!equals(*result, DCM_PatientID, "Synthetic-Patient") ||
         !equals(*result, DCM_StudyInstanceUID, "2.25.222")))
      return 1;
  }
}
