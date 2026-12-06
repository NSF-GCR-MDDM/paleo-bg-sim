#include "PaleoSimMessenger.hh"
#include <set>
#include <fstream>

G4String PaleoSimMessenger::GetDefaultOutputPathForFormat(const G4String& fmt) const {
    return "outputFiles/output.root";
}


PaleoSimMessenger::PaleoSimMessenger() {    
    /////////////////////
    //Geometry commands//
    /////////////////////
    fGeomDirectory = new G4UIdirectory("/geom/");
    fGeomDirectory->SetGuidance("Controls for geometry");

    fSetGeometryMacroCmd = new G4UIcmdWithAString("/geom/setGeometry", this);
    fSetGeometryMacroCmd->SetGuidance("Set full path to geometry macro file to load.");
    fSetGeometryMacroCmd->SetParameterName("filepath", false); //true = optional, false = required
    fSetGeometryMacroCmd->SetDefaultValue(fGeometryMacroPath); // Purely for documentation

    ///////////////////
    //Output commands//
    ///////////////////
    fOutputDirectory = new G4UIdirectory("/output/");
    fOutputDirectory->SetGuidance("Controls for output writing");

    fSetOutputFormatCmd = new G4UIcmdWithAString("/output/setOutputFormat", this);
    fSetOutputFormatCmd->SetGuidance("Set output format: 'root'");
    fSetOutputFormatCmd->SetParameterName("fOutputFormat", true);
    fSetOutputFormatCmd->SetDefaultValue(fOutputFormat);

    fSetPrimariesTreeStatusCmd = new G4UIcmdWithABool("/output/setPrimariesTreeStatus", this);
    fSetPrimariesTreeStatusCmd->SetGuidance("Enable tracking of primary generation properties");
    fSetPrimariesTreeStatusCmd->SetParameterName("fPrimariesTreeStatus", true);
    fSetPrimariesTreeStatusCmd->SetDefaultValue(fPrimariesTreeStatus);

    fSetMINTreeStatusCmd = new G4UIcmdWithABool("/output/setMINTreeStatus", this);
    fSetMINTreeStatusCmd->SetGuidance("Enable tracking of muon-induced neutrons");
    fSetMINTreeStatusCmd->SetParameterName("fMINTreeStatus", true);
    fSetMINTreeStatusCmd->SetDefaultValue(fMINTreeStatus);

    fSetNeutronTallyTreeVolumesCmd = new G4UIcmdWithAString("/output/setNeutronTallyTreeVolumes", this);
    fSetNeutronTallyTreeVolumesCmd->SetGuidance("List of names of volumes to track neutrons entering, separated by spaces");
    fSetNeutronTallyTreeVolumesCmd->SetParameterName("fNeutronTallyTreeVolumes", true);

    fSetSecondaryCaptureTreeVolumesCmd = new G4UIcmdWithAString("/output/setSecondaryCaptureTreeVolumes", this);
    fSetSecondaryCaptureTreeVolumesCmd->SetGuidance("Pair of names of volumes to capture secondaries crossing the boundary between, separated by a space");
    fSetSecondaryCaptureTreeVolumesCmd->SetParameterName("fSecondaryCaptureTreeVolumes", true);

    fSetRecoilTreeVolumesCmd = new G4UIcmdWithAString("/output/setRecoilTreeVolumes", this);
    fSetRecoilTreeVolumesCmd->SetGuidance("List of names of volumes to track nuclear recoils in, separated by spaces");
    fSetRecoilTreeVolumesCmd->SetParameterName("fRecoilTreeVolumes", true);

    fSetDamageTreeStatusCmd = new G4UIcmdWithABool("/output/setDamageTreeStatus", this);
    fSetDamageTreeStatusCmd->SetGuidance("Enable output of lattice damage segments and potential vacancies");
    fSetDamageTreeStatusCmd->SetParameterName("fDamageTreeStatus", true);
    fSetDamageTreeStatusCmd->SetDefaultValue(fDamageTreeStatus);

    fSetVRMLStatusCmd = new G4UIcmdWithABool("/output/setVRMLOutputStatus", this);
    fSetVRMLStatusCmd->SetGuidance("If true, will save vrml file of geometry in current folder with same name as geometry macro.");
    fSetVRMLStatusCmd->SetParameterName("fVRMLStatus", true); 
    fSetVRMLStatusCmd->SetDefaultValue(fVRMLStatus); 

    //////////////////////
    //Generator commands//
    //////////////////////
    fGeneratorDirectory = new G4UIdirectory("/generator/");
    fGeneratorDirectory->SetGuidance("Controls for generator");

    fSourceTypeCmd = new G4UIcmdWithAString("/generator/setSourceType", this);
    fSourceTypeCmd->SetGuidance("Set the source type");
    fSourceTypeCmd->SetParameterName("fSourceType", true);
    fSourceTypeCmd->SetDefaultValue(fSourceType);

    fNPSCmd = new G4UIcmdWithAString("/generator/setNPS", this);    
    fNPSCmd->SetGuidance("Set number of events to throw");
    fNPSCmd->SetParameterName("fNPS", true);
    fNPSCmd->SetDefaultValue(G4String(std::to_string(fNPS)));

    //Add your own generator commands here
    //CUSTOM_GENERATOR_HOOK
    //
    //Mei & Hime muon generator
    fMeiHimeGeneratorDirectory = new G4UIdirectory("/generator/meiHimeMuonGenerator/");
    fMeiHimeGeneratorDirectory->SetGuidance("Controls for Mei & Hime muon generator");

    fMeiHimeMuonDepthCmd = new G4UIcmdWithADoubleAndUnit("/generator/meiHimeMuonGenerator/setMuonEffectiveDepth", this);
    fMeiHimeMuonDepthCmd->SetGuidance("Set the effective muon depth for generation");
    fMeiHimeMuonDepthCmd->SetParameterName("fMeiHimeMuonDepth", true);
    fMeiHimeMuonDepthCmd->SetRange("fMeiHimeMuonDepth >= 0.");
    fMeiHimeMuonDepthCmd->SetDefaultUnit("km");
    fMeiHimeMuonDepthCmd->SetDefaultValue(fMeiHimeMuonDepth);

    //Mute generator
    fMuteGeneratorDirectory = new G4UIdirectory("/generator/muteGenerator/");
    fMuteGeneratorDirectory->SetGuidance("Controls for Mute Generator");

    fSetMuteHistFilenameCmd = new G4UIcmdWithAString("/generator/muteGenerator/setMuteHistFilename", this);
    fSetMuteHistFilenameCmd->SetGuidance("File containing 'muonHist' TH3D with Slant Depths(kmwe) on x, GeV on y, and Theta (rad) on z");
    fSetMuteHistFilenameCmd->SetParameterName("muteHistFilename", true);
    fSetMuteHistFilenameCmd->SetDefaultValue(fMuteHistFilename);

    fSetMuteOverburdenTypeCmd = new G4UIcmdWithAString("/generator/muteGenerator/setMuteOverburdenType", this);
    fSetMuteOverburdenTypeCmd->SetGuidance("Overburden type: flat or mountain");
    fSetMuteOverburdenTypeCmd->SetParameterName("muteOverburdenType", true);
    fSetMuteOverburdenTypeCmd->SetDefaultValue(fMuteOverburdenType);

    fSetMuteMountainProfileFilenameCmd = new G4UIcmdWithAString("/generator/muteGenerator/setMuteMountainProfileFilename", this);
    fSetMuteMountainProfileFilenameCmd->SetGuidance("Text file containing MUTE mountain profile");
    fSetMuteMountainProfileFilenameCmd->SetParameterName("muteMountainProfileFilename", true);
    fSetMuteMountainProfileFilenameCmd->SetDefaultValue(fMuteMountainProfileFilename);

    fSetMuteFluxDepthCmd = new G4UIcmdWithADoubleAndUnit("/generator/muteGenerator/setMuteFluxDepth", this);
    fSetMuteFluxDepthCmd->SetGuidance("Depth at which MUTE flux was generated, in kmwe");
    fSetMuteFluxDepthCmd->SetParameterName("muteFluxDepth", true);
    fSetMuteFluxDepthCmd->SetDefaultValue(fMuteFluxDepth);

    fSetMuteFluxNormalizationCmd = new G4UIcmdWithADouble("/generator/muteGenerator/setMuteFluxNormalization", this);
    fSetMuteFluxNormalizationCmd->SetGuidance("Total muon flux given by MUTE, in counts per cm^2 per s");
    fSetMuteFluxNormalizationCmd->SetParameterName("muteFluxNormalization", true);
    fSetMuteFluxNormalizationCmd->SetDefaultValue(fMuteFluxNormalization);

    //CRY generator
    fCRYGeneratorDirectory = new G4UIdirectory("/generator/cry/");
    fCRYGeneratorDirectory->SetGuidance("Controls for Cry Generator");

    fSetCRYFilenameCmd = new G4UIcmdWithAString("/generator/cry/setCRYFilename", this);
    fSetCRYFilenameCmd->SetGuidance("Pass in output of cryGenerator code (root file)");
    fSetCRYFilenameCmd->SetParameterName("fCRYFilename", true);
    fSetCRYFilenameCmd->SetDefaultValue(fCRYFilename);

    //Captured Particle(secondaryCaptureTree) generator
    fSCTGeneratorDirectory = new G4UIdirectory("/generator/SCTGenerator/");
    fSCTGeneratorDirectory->SetGuidance("Controls for SCT Generator");

    fSetSCTFilenameCmd = new G4UIcmdWithAString("/generator/SCTGenerator/setSCTFilename", this);
    fSetSCTFilenameCmd->SetGuidance("Pass in output containing secondaryCaptureTree (root file)");
    fSetSCTFilenameCmd->SetParameterName("fSCTFilename", true);
    fSetSCTFilenameCmd->SetDefaultValue(fSCTFilename);

    fSetSCTBootstrapCmd = new G4UIcmdWithAString("/generator/SCTGenerator/setSCTBootstrap", this);
    fSetSCTFilenameCmd->SetGuidance("Specify bootstrapping method: standard or rrs");
    fSetSCTFilenameCmd->SetParameterName("fSCTBootstrap", true);
    fSetSCTFilenameCmd->SetDefaultValue(fSCTBootstrap);

    //Volumetric Source Generator
    fVolumetricSourceDirectory = new G4UIdirectory("/generator/VolumetricSource/");
    fVolumetricSourceDirectory->SetGuidance("Controls for Volumetric Source Generator");

    fSetVolumetricSourceVolumeNameCmd = new G4UIcmdWithAString("/generator/VolumetricSource/setVolumeName",this);
    fSetVolumetricSourceVolumeNameCmd->SetGuidance("Set Volumetric source name, must be defined in geometry file");
    fSetVolumetricSourceVolumeNameCmd->SetParameterName("fVolumetricSourceVolumeName", true);
    fSetVolumetricSourceVolumeNameCmd->SetDefaultValue(fVolumetricSourceVolumeName);
    fSetVolumetricSourcePDGCodeCmd = new G4UIcmdWithAnInteger("/generator/VolumetricSource/setPDGCode",this);
    fSetVolumetricSourcePDGCodeCmd->SetGuidance("Input PDG code of particle to throw");
    fSetVolumetricSourcePDGCodeCmd->SetParameterName("fVolumetricSourcePDGCode", true);
    fSetVolumetricSourcePDGCodeCmd->SetDefaultValue(fVolumetricSourcePDGCode);
    fSetVolumetricSourceTypeCmd = new G4UIcmdWithAString("/generator/VolumetricSource/setVolumetricSourceType",this);
    fSetVolumetricSourceTypeCmd->SetGuidance("Set Volumetric source type: 'mono' or 'hist'");
    fSetVolumetricSourceTypeCmd->SetParameterName("fVolumetricSourceType", true);
    fSetVolumetricSourceTypeCmd->SetDefaultValue(fVolumetricSourceType);
    //Root 'hist'
    fSetVolumetricSourceSpectrumFilenameCmd = new G4UIcmdWithAString("/generator/VolumetricSource/setVolumetricSourceSpectrumFilename",this);
    fSetVolumetricSourceSpectrumFilenameCmd->SetGuidance("Input name of root file with spectrum TH1D or TH1F and energy in MeV");
    fSetVolumetricSourceSpectrumFilenameCmd->SetParameterName("fVolumetricSourceSpectrumFilename", true);
    fSetVolumetricSourceSpectrumFilenameCmd->SetDefaultValue(fVolumetricSourceSpectrumFilename);
    fSetVolumetricSourceSpectrumHistNameCmd = new G4UIcmdWithAString("/generator/VolumetricSource/setVolumetricSourceSpectrumHistName",this);
    fSetVolumetricSourceSpectrumHistNameCmd->SetGuidance("Input name of TH1D or TH1F with energy in MeV!");
    fSetVolumetricSourceSpectrumHistNameCmd->SetParameterName("fVolumetricSourceSpectrumHistName", true);
    fSetVolumetricSourceSpectrumHistNameCmd->SetDefaultValue(fVolumetricSourceSpectrumHistName);
    //'mono'
    fSetVolumetricSourceMonoEnergyCmd = new G4UIcmdWithADoubleAndUnit("/generator/VolumetricSource/setVolumetricSourceMonoEnergy", this);
    fSetVolumetricSourceMonoEnergyCmd->SetGuidance("Set energy and unit of particles");
    fSetVolumetricSourceMonoEnergyCmd->SetParameterName("fVolumetricSourceMonoEnergy", true);
    fSetVolumetricSourceMonoEnergyCmd->SetRange("fVolumetricSourceMonoEnergy >= 0.");
    fSetVolumetricSourceMonoEnergyCmd->SetDefaultUnit("MeV");
    fSetVolumetricSourceMonoEnergyCmd->SetDefaultValue(fVolumetricSourceMonoEnergy);

    //Beam Source Generator
    fBeamSourceGeneratorDirectory = new G4UIdirectory("/generator/beamSource/");
    fBeamSourceGeneratorDirectory->SetGuidance("Controls for Beam Source Generator");
    //
    fSetBeamSourcePDGCodeCmd = new G4UIcmdWithAnInteger("/generator/beamSource/setPDGCode",this);
    fSetBeamSourcePDGCodeCmd->SetGuidance("Input PDG code of particle to throw");
    fSetBeamSourcePDGCodeCmd->SetParameterName("fBeamSourcePDGCode", true);
    fSetBeamSourcePDGCodeCmd->SetDefaultValue(fBeamSourcePDGCode);
    fSetBeamSourceTypeCmd = new G4UIcmdWithAString("/generator/beamSource/setSpectrumType",this);
    fSetBeamSourceTypeCmd->SetGuidance("Set beam source spectrum type: 'mono' or 'hist' (must be 'hist' for hist2D direction type)");
    fSetBeamSourceTypeCmd->SetParameterName("fBeamSourceType", true);
    fSetBeamSourceTypeCmd->SetDefaultValue(fBeamSourceType);
    fSetBeamSourceDirectionTypeCmd = new G4UIcmdWithAString("/generator/beamSource/setDirectionType",this);
    fSetBeamSourceDirectionTypeCmd->SetGuidance("Set direction sampling: 'fixed', 'isotropic', 'cosine', or 'hist2D'");
    fSetBeamSourceDirectionTypeCmd->SetParameterName("fBeamSourceDirectionType", true);
    fSetBeamSourceDirectionTypeCmd->SetDefaultValue(fBeamSourceDirectionType);
    //Root 'hist'
    fSetBeamSourceSpectrumFilenameCmd = new G4UIcmdWithAString("/generator/beamSource/setSpectrumFilename",this);
    fSetBeamSourceSpectrumFilenameCmd->SetGuidance("Input name of root file with TH1 (energy in MeV) or TH2 (x = cos(theta), y = energy in MeV)");
    fSetBeamSourceSpectrumFilenameCmd->SetParameterName("fBeamSourceSpectrumFilename", true);
    fSetBeamSourceSpectrumFilenameCmd->SetDefaultValue(fBeamSourceSpectrumFilename);
    fSetBeamSourceSpectrumHistNameCmd = new G4UIcmdWithAString("/generator/beamSource/setSpectrumHistName",this);
    fSetBeamSourceSpectrumHistNameCmd->SetGuidance("Input name of TH1 or TH2 in the spectrum file");
    fSetBeamSourceSpectrumHistNameCmd->SetParameterName("fBeamSourceSpectrumHistName", true);
    fSetBeamSourceSpectrumHistNameCmd->SetDefaultValue(fBeamSourceSpectrumHistName);
    //'mono'
    fSetBeamSourceMonoEnergyCmd = new G4UIcmdWithADoubleAndUnit("/generator/beamSource/setMonoEnergy", this);
    fSetBeamSourceMonoEnergyCmd->SetGuidance("Set energy and unit of particles");
    fSetBeamSourceMonoEnergyCmd->SetParameterName("fBeamSourceMonoEnergy", true);
    fSetBeamSourceMonoEnergyCmd->SetRange("fBeamSourceMonoEnergy > 0.");
    fSetBeamSourceMonoEnergyCmd->SetDefaultUnit("MeV");
    fSetBeamSourceMonoEnergyCmd->SetDefaultValue(fBeamSourceMonoEnergy);
    //Geometric properties
    fSetBeamSourceRadiusCmd = new G4UIcmdWithADoubleAndUnit("/generator/beamSource/setRadius", this);
    fSetBeamSourceRadiusCmd->SetGuidance("Set radius of the emission disk");
    fSetBeamSourceRadiusCmd->SetParameterName("fBeamSourceRadius", true);
    fSetBeamSourceRadiusCmd->SetRange("fBeamSourceRadius >= 0.");
    fSetBeamSourceRadiusCmd->SetDefaultUnit("cm");
    fSetBeamSourceRadiusCmd->SetDefaultValue(fBeamSourceRadius);
    fSetBeamSourcePositionCmd = new G4UIcmdWith3VectorAndUnit("/generator/beamSource/setPosition", this);
    fSetBeamSourcePositionCmd->SetGuidance("Set position of center of the emission disk");
    fSetBeamSourcePositionCmd->SetDefaultUnit("cm");
    fSetBeamSourcePositionCmd->SetDefaultValue(fBeamSourcePosition);
    fSetBeamSourceAxisCmd = new G4UIcmdWith3Vector("/generator/beamSource/setAxis", this);
    fSetBeamSourceAxisCmd->SetGuidance("Set beam axis: disk normal, 'fixed' direction, and reference axis for 'cosine' and 'hist2D'");
    fSetBeamSourceAxisCmd->SetDefaultValue(fBeamSourceAxis);
}

PaleoSimMessenger::~PaleoSimMessenger() {
    // Free VolumeDefinitions
    for (auto* vol : fVolumes) delete vol;
    fVolumes.clear();

    // Delete all G4UI command objects you created
    delete fGeomDirectory;
    delete fSetGeometryMacroCmd;

    delete fOutputDirectory;
    delete fSetPrimariesTreeStatusCmd;
    delete fSetMINTreeStatusCmd;
    delete fSetNeutronTallyTreeVolumesCmd;
    delete fSetSecondaryCaptureTreeVolumesCmd;
    delete fSetRecoilTreeVolumesCmd;
    delete fSetDamageTreeStatusCmd;
    delete fSetVRMLStatusCmd;

    delete fGeneratorDirectory;
    delete fSourceTypeCmd;
    delete fNPSCmd;

    //CUSTOM_GENERATOR_HOOK
    //Memory management
    //
    //MeiHimeGenerator
    delete fMeiHimeGeneratorDirectory;
    delete fMeiHimeMuonDepthCmd;
    //
    //Mute generator
    delete fMuteGeneratorDirectory;
    delete fSetMuteHistFilenameCmd;
    delete fSetMuteMountainProfileFilenameCmd;
    delete fSetMuteOverburdenTypeCmd;
    delete fSetMuteFluxDepthCmd;
    delete fSetMuteFluxNormalizationCmd;
    //CRY
    delete fCRYGeneratorDirectory;
    delete fSetCRYFilenameCmd;
    //SCT
    delete fSCTGeneratorDirectory;
    delete fSetSCTFilenameCmd;
    //Volumetric source
    delete fVolumetricSourceDirectory;
    delete fSetVolumetricSourceVolumeNameCmd;
    delete fSetVolumetricSourcePDGCodeCmd;
    delete fSetVolumetricSourceTypeCmd;
    delete fSetVolumetricSourceSpectrumFilenameCmd;
    delete fSetVolumetricSourceSpectrumHistNameCmd;
    delete fSetVolumetricSourceMonoEnergyCmd;
    //
    //Beam source
    delete fBeamSourceGeneratorDirectory;
    delete fSetBeamSourcePDGCodeCmd;
    delete fSetBeamSourceTypeCmd;
    delete fSetBeamSourceDirectionTypeCmd;
    delete fSetBeamSourceSpectrumFilenameCmd;
    delete fSetBeamSourceSpectrumHistNameCmd;
    delete fSetBeamSourceMonoEnergyCmd;
    delete fSetBeamSourceRadiusCmd;
    delete fSetBeamSourcePositionCmd;
    delete fSetBeamSourceAxisCmd;
    delete fSetOutputFormatCmd;
}

void PaleoSimMessenger::SetNewValue(G4UIcommand* command, G4String newValue) {
    //Geometry
    if (command == fSetGeometryMacroCmd) {
        G4String geomPath;
        G4String messengerPath = __FILE__;
        G4String sourceDir = messengerPath.substr(0, messengerPath.find_last_of("/"));
        geomPath = sourceDir + "/.." + newValue;
        G4cout << "Opening geometry file from " << geomPath << "\n" << G4endl;


        std::ifstream file(geomPath);
        if (!file.good()) {
            G4Exception("PaleoSimMessenger", "InvalidGeometryMacro", FatalException,
                        ("Specified geometry macro file does not exist: " + newValue).c_str());
        }
        fGeometryMacroPath = geomPath;
        G4cout << "Geometry macro file set in macro to: " << geomPath << G4endl;
    }
    
    // Output
    else if (command == fSetPrimariesTreeStatusCmd) {
        fPrimariesTreeStatus = fSetPrimariesTreeStatusCmd->GetNewBoolValue(newValue);
        G4cout << "Primaries tree output set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetMINTreeStatusCmd) {    
        fMINTreeStatus = fSetMINTreeStatusCmd->GetNewBoolValue(newValue);
        G4cout << "Muon-induced neutron tree output set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetNeutronTallyTreeVolumesCmd) {
        std::istringstream iss(newValue);
        G4String name;
        G4cout << "Neutron tally tree will track neutrons entering volumes: " << G4endl;
        while (iss >> name) {
            fNeutronTallyTreeVolumes.push_back(name);
            G4cout << "\t" << name << G4endl;
        }
    }
    else if (command == fSetSecondaryCaptureTreeVolumesCmd) {
        std::istringstream iss(newValue);
        G4String name;
        G4cout << "Secondary capture tree will capture secondaries passing through the boundary between volumes: " << G4endl;
        while (iss >> name) {
            fSecondaryCaptureTreeVolumes.push_back(name);
            G4cout << "\t" << name << G4endl;
        }
    }
    else if (command == fSetDamageTreeStatusCmd) {
        fDamageTreeStatus = fSetDamageTreeStatusCmd->GetNewBoolValue(newValue);
        G4cout << "Damage tree output set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetRecoilTreeVolumesCmd) {
        std::istringstream iss(newValue);
        G4String name;
        G4cout << "Recoil tree will track nuclear recoils in volumes: " << G4endl;
        while (iss >> name) {
            fRecoilTreeVolumes.push_back(name);
            G4cout << "\t" << name << G4endl;
        }
    }
    else if (command == fNPSCmd) {
        fNPS = std::stoll(newValue);
        G4cout << "NPS set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetVRMLStatusCmd) {
        fVRMLStatus = fSetVRMLStatusCmd->GetNewBoolValue(newValue);
        G4cout << "VRML file will be written in current directory"<< G4endl;
    }
    else if (command == fSetOutputFormatCmd) {
      if (newValue != "root") {
          G4Exception("SetNewValue", "BadOutputFormat", FatalException,"/output/setOutputFormat accepts only 'root'");
      }
      SetOutputFormat(newValue);
      G4cout << "Output format set in macro to: " << newValue << G4endl;
    }
    
    //Generator
    else if (command == fSourceTypeCmd) {
        fSourceType = newValue;
        G4cout << "Generator set in macro to: " << newValue << G4endl;
    }

    //CUSTOM_GENERATOR_HOOK
    //Set custom parameters for generators from messenger here
    //
    //Mei & Hime 2006
    else if (command == fMeiHimeMuonDepthCmd) {
        fMeiHimeMuonDepth = fMeiHimeMuonDepthCmd->GetNewDoubleValue(newValue);
        G4cout << "Effective muon depth set in macro to: " << newValue << G4endl;
    }
    //Mute
    else if (command == fSetMuteHistFilenameCmd) {
        fMuteHistFilename = newValue;
        G4cout << "Mei Hist filename set to " << newValue << G4endl;
        if (fMuteHistFilename.empty()) {
            G4Exception("SetNewValue", "EmptyMuteFile", FatalException,
                        "/generator/muteGenerator/setMuteHistFilename needs an argument");
        }
    }
    else if (command == fSetMuteMountainProfileFilenameCmd) {
        fMuteMountainProfileFilename = newValue;
        G4cout << "MUTE Mountain profile set to " << newValue << G4endl;
        if (fMuteMountainProfileFilename.empty()) {
            G4Exception("SetNewValue", "EmptyMuteMountainProfileFile", FatalException,
                        "/generator/muteGenerator/setMuteMountainProfileFilename needs an argument");
        }
    }
    else if (command == fSetMuteOverburdenTypeCmd) {
        fMuteOverburdenType = newValue;
        if (newValue == "flat" || newValue == "mountain") {
            G4cout << "MUTE overburden type set to " << newValue << G4endl;
        }
        else {
            G4Exception("SetNewValue", "InvalidMuteOverbudenType", FatalException, 
                        "/generator/muteGenerator/setMuteOverburdenType must be set to flat or mountain");
        }
    }

    else if (command == fSetMuteFluxDepthCmd) {
        fMuteFluxDepth = fSetMuteFluxDepthCmd->GetNewDoubleValue(newValue);
        G4cout << "MUTE flux depth set in macro to: " << newValue << G4endl;
    }

    else if (command == fSetMuteFluxNormalizationCmd) {
        fMuteFluxNormalization = fSetMuteFluxNormalizationCmd->GetNewDoubleValue(newValue);
        G4cout << "MUTE total flux set in macro to: " << newValue << G4endl;
    }

    //CRY
    else if (command == fSetCRYFilenameCmd) {
        fCRYFilename = newValue;
        G4cout << "Cry filename set to " << newValue << G4endl;
        if (fCRYFilename.empty()) {
            G4Exception("SetNewValue", "EmptyCryFile", FatalException,
                        "/generator/cry/setCRYFilename needs an argument");
        }
    }
    //SCT
    else if (command == fSetSCTFilenameCmd) {
        fSCTFilename = newValue;
        G4cout << "SCTGenerator filename set to " << newValue << G4endl;
        if (fSCTFilename.empty()) {
            G4Exception("SetNewValue", "EmptySCTFile", FatalException,
                        "/generator/SCTGenerator/setSCTFilename needs an argument");
        }
    }
    else if (command == fSetSCTBootstrapCmd) {
        fSCTBootstrap = newValue;
        G4cout << "SCTBootstrap set to " << newValue << G4endl;
    }
    //Volumetric source
    else if (command == fSetVolumetricSourceVolumeNameCmd) {
        fVolumetricSourceVolumeName = newValue;
        G4cout << "Volumetric source volume set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetVolumetricSourcePDGCodeCmd) {
        fVolumetricSourcePDGCode = fSetVolumetricSourcePDGCodeCmd->GetNewIntValue(newValue);
        G4cout << "Volumetric source PDG code set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetVolumetricSourceTypeCmd) {
        fVolumetricSourceType = newValue;
        if (fVolumetricSourceType.empty()) {
            G4Exception("SetNewValue", "EmptyVolumetricSourceCmd", FatalException,
                        "/generator/VolumetricSource/setVolumetricSourceType needs an argument ('mono' or 'hist')");
        }
        if (fVolumetricSourceType!="mono" && fVolumetricSourceType!="hist") {
            G4Exception("SetNewValue", "BadVolumetricSourceType", FatalException,
                        "/generator/VolumetricSource/setVolumetricSourceType acceptable commands are 'mono' or 'hist'");
        }
        G4cout << "Volumetric source type set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetVolumetricSourceSpectrumFilenameCmd) {
        fVolumetricSourceSpectrumFilename = newValue;
        if (fVolumetricSourceSpectrumFilename.empty()) {
            G4Exception("SetNewValue", "EmtpyVolumetricSourceFilename", FatalException,
                        "/generator/VolumetricSource/setVolumetricSourceFilename needs an argument");
        }
        G4cout << "Volumetric source filename set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetVolumetricSourceSpectrumHistNameCmd) {
        fVolumetricSourceSpectrumHistName = newValue;
        if (fVolumetricSourceSpectrumHistName.empty()) {
            G4Exception("SetNewValue", "EmtpyVolumetricSourceHistName", FatalException,
                        "/generator/VolumetricSource/setVolumetricSourceHistName needs an argument");
        }
        G4cout << "Volumetric source hist name set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetVolumetricSourceMonoEnergyCmd) {
        fVolumetricSourceMonoEnergy = fSetVolumetricSourceMonoEnergyCmd->GetNewDoubleValue(newValue);
        G4cout << "Volumetric source energy set in macro to: " << newValue << G4endl;
    }

    //Beam source
    else if (command == fSetBeamSourcePDGCodeCmd) {
        fBeamSourcePDGCode = fSetBeamSourcePDGCodeCmd->GetNewIntValue(newValue);
        G4cout << "Beam source PDG code set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetBeamSourceTypeCmd) {
        fBeamSourceType = newValue;
        if (fBeamSourceType!="mono" && fBeamSourceType!="hist") {
            G4Exception("SetNewValue", "BadBeamSourceType", FatalException,
                        "/generator/beamSource/setSpectrumType acceptable values are 'mono' or 'hist'");
        }
        G4cout << "Beam source spectrum type set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetBeamSourceDirectionTypeCmd) {
        fBeamSourceDirectionType = newValue;
        if (fBeamSourceDirectionType!="fixed" && fBeamSourceDirectionType!="isotropic" &&
            fBeamSourceDirectionType!="cosine" && fBeamSourceDirectionType!="hist2D") {
            G4Exception("SetNewValue", "BadBeamSourceDirectionType", FatalException,
                        "/generator/beamSource/setDirectionType acceptable values are 'fixed', 'isotropic', 'cosine', or 'hist2D'");
        }
        G4cout << "Beam source direction type set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetBeamSourceSpectrumFilenameCmd) {
        fBeamSourceSpectrumFilename = newValue;
        if (fBeamSourceSpectrumFilename.empty()) {
            G4Exception("SetNewValue", "EmptyBeamSourceFilename", FatalException,
                        "/generator/beamSource/setSpectrumFilename needs an argument");
        }
        G4cout << "Beam source spectrum filename set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetBeamSourceSpectrumHistNameCmd) {
        fBeamSourceSpectrumHistName = newValue;
        if (fBeamSourceSpectrumHistName.empty()) {
            G4Exception("SetNewValue", "EmptyBeamSourceHistName", FatalException,
                        "/generator/beamSource/setSpectrumHistName needs an argument");
        }
        G4cout << "Beam source hist name set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetBeamSourceMonoEnergyCmd) {
        fBeamSourceMonoEnergy = fSetBeamSourceMonoEnergyCmd->GetNewDoubleValue(newValue);
        G4cout << "Beam source energy set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetBeamSourceRadiusCmd) {
        fBeamSourceRadius = fSetBeamSourceRadiusCmd->GetNewDoubleValue(newValue);
        G4cout << "Beam source radius set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetBeamSourcePositionCmd) {
        fBeamSourcePosition = fSetBeamSourcePositionCmd->GetNew3VectorValue(newValue);
        G4cout << "Beam source position set in macro to: " << newValue << G4endl;
    }
    else if (command == fSetBeamSourceAxisCmd) {
        fBeamSourceAxis = fSetBeamSourceAxisCmd->GetNew3VectorValue(newValue);
        if (fBeamSourceAxis.mag2() == 0.) {
            G4Exception("SetNewValue", "ZeroBeamSourceAxis", FatalException,
                        "/generator/beamSource/setAxis cannot be the zero vector");
        }
        G4cout << "Beam source axis set in macro to: " << newValue << G4endl;
    }
}

/////////////////////////////
///////ERROR CHECKER/////////
/////////////////////////////
void PaleoSimMessenger::CheckForMacroErrors() {
    //Check the user-specified volume for neutronTallyTree exists. If so, enable output
    for (auto volumeName: fNeutronTallyTreeVolumes) {
        if (!PaleoSimMessenger::VolumeNameExists(volumeName)) {
            G4Exception("PaleoSimMessenger", "BadNeutronTallyTreeVolume", FatalException,
            ("Tried to track neutrons entering "+volumeName+" but volume not found in geometry!").c_str());
        }
    }
    if (fNeutronTallyTreeVolumes.size()>0) {
        fNeutronTallyTreeStatus = true;
    }

    //Check the user-specified volumes for secondaryCaptureTree exist. If so, enable output
    for (auto volumeName: fSecondaryCaptureTreeVolumes) {
        if (!PaleoSimMessenger::VolumeNameExists(volumeName)) {
            G4Exception("PaleoSimMessenger", "BadSecondaryCaptureTreeVolume", FatalException, 
            ("Tried to track secondaries passing through "+volumeName+" but volume not found in geometry!").c_str());
        }
    }
    if (fSecondaryCaptureTreeVolumes.size()==2) {
        fSecondaryCaptureTreeStatus = true;
    }
    else if (fSecondaryCaptureTreeVolumes.size()>0) {
        G4Exception("PaleoSimMessenger", "BadSecondaryCaptureTreeVolume", FatalException,
        "Can not define boundary between volumes; exactly two volumes expected!");
    }

    //Check the user-specified volume for recoilTree exists. If so, enable output
    for (auto volumeName: fRecoilTreeVolumes) {
        if (!PaleoSimMessenger::VolumeNameExists(volumeName)) {
            G4Exception("PaleoSimMessenger", "BadRecoilTreeVolume", FatalException,
            ("Tried to track recoils in "+volumeName+" but volume not found in geometry!").c_str());
        }
    }
    if (fRecoilTreeVolumes.size()>0) {
        fRecoilTreeStatus = true;
    }
    if (fDamageTreeStatus && !fRecoilTreeStatus) {
        G4Exception("PaleoSimMessenger", "MissingRecoilTree", FatalException, "damageTree requires recoilTree volumes to be specified.");
    }

    //Beam source: settings that depend on each other
    if (fSourceType == "beamSource") {
        if (fBeamSourceDirectionType == "hist2D" && fBeamSourceType != "hist") {
            G4Exception("PaleoSimMessenger", "BadBeamSourceSettings", FatalException,
                        "Beam source direction type 'hist2D' requires spectrum type 'hist'");
        }
        if (fBeamSourceType == "hist" &&
            (fBeamSourceSpectrumFilename.empty() || fBeamSourceSpectrumHistName.empty())) {
            G4Exception("PaleoSimMessenger", "BadBeamSourceSettings", FatalException,
                        "Beam source spectrum type 'hist' requires setSpectrumFilename and setSpectrumHistName");
        }
    }

    //Make sure we have at least one volume
    if (fVolumes.size()==0) {
        G4Exception("PaleoSimMessenger", "No volumes", FatalException,
                        "No volumes found!");
    }
}
