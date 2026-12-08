# Macro Command Options

Automatically generated from PaleoSimMessenger.hh and PaleoSimMessenger.cc with genMacroDoc.py

Last generated on: 2026-11-23 15:04

## /geom/

- **/geom/setGeometry** (optional) — `filepath`
  - Description: Set full path to geometry macro file to load.
  - Default: `""`

## /output/

- **/output/setOutputFormat** (optional) — `fOutputFormat`
  - Description: Set output format: 'root'
  - Default: `fmt`

- **/output/setPrimariesTreeStatus** (optional) — `fPrimariesTreeStatus`
  - Description: Enable tracking of primary generation properties
  - Default: `true`

- **/output/setMINTreeStatus** (optional) — `fMINTreeStatus`
  - Description: Enable tracking of muon-induced neutrons
  - Default: `false`

- **/output/setNeutronTallyTreeVolumes** (optional) — `fNeutronTallyTreeVolumes`
  - Description: List of names of volumes to track neutrons entering, separated by spaces

- **/output/setSecondaryCaptureTreeVolumes** (optional) — `fSecondaryCaptureTreeVolumes`
  - Description: Pair of names of volumes to capture secondaries crossing the boundary between, separated by a space

- **/output/setRecoilTreeVolumes** (optional) — `fRecoilTreeVolumes`
  - Description: List of names of volumes to track nuclear recoils in, separated by spaces

- **/output/setVRMLOutputStatus** (optional) — `fVRMLStatus`
  - Description: If true, will save vrml file of geometry in current folder with same name as geometry macro.
  - Default: `false`

## /generator/

- **/generator/setSourceType** (optional) — `fSourceType`
  - Description: Set the source type
  - Default: `nullptr`

- **/generator/setNPS** (optional) — `fNPS`
  - Description: Set number of events to throw

### /generator/meiHimeMuonGenerator/

- **/generator/meiHimeMuonGenerator/setMuonEffectiveDepth** (optional) — `fMeiHimeMuonDepth`
  - Description: Set the effective muon depth for generation
  - Default: `nullptr`
  - Units: `km`
  - Valid range: `fMeiHimeMuonDepth >= 0.`

### /generator/muteGenerator/

- **/generator/muteGenerator/setMuteHistFilename** (optional) — `muteHistFilename`
  - Description: File containing 'muonHist' TH3D with Slant Depths(kmwe) on x, GeV on y, and Theta (rad) on z
  - Default: `""`

- **/generator/muteGenerator/setMuteOverburdenType** (optional) — `muteOverburdenType`
  - Description: Overburden type: flat or mountain
  - Default: `"flat"`

- **/generator/muteGenerator/setMuteMountainProfileFilename** (optional) — `muteMountainProfileFilename`
  - Description: Text file containing MUTE mountain profile
  - Default: `""`

- **/generator/muteGenerator/setMuteFluxDepth** (optional) — `muteFluxDepth`
  - Description: Depth at which MUTE flux was generated, in kmwe
  - Default: `6.*km`

- **/generator/muteGenerator/setMuteFluxNormalization** (optional) — `muteFluxNormalization`
  - Description: Total muon flux given by MUTE, in counts per cm^2 per s
  - Default: `0`

### /generator/cry/

- **/generator/cry/setCRYFilename** (optional) — `fCRYFilename`
  - Description: Pass in output of cryGenerator code (root file)
  - Default: `""`

### /generator/SCTGenerator/

- **/generator/SCTGenerator/setSCTFilename** (optional) — `fSCTFilename`
  - Description: Pass in output containing secondaryCaptureTree (root file)
  - Default: `""`

- **/generator/SCTGenerator/setSCTBootstrap** (optional) — `fSCTBootstrap`
  - Description: Specify bootstrapping method: standard or rrs
  - Default: `"standard"`

### /generator/VolumetricSource/

- **/generator/VolumetricSource/setVolumeName** (optional) — `fVolumetricSourceVolumeName`
  - Description: Set Volumetric source name, must be defined in geometry file
  - Default: `val; }`

- **/generator/VolumetricSource/setPDGCode** (optional) — `fVolumetricSourcePDGCode`
  - Description: Input PDG code of particle to throw
  - Default: `val; }`

- **/generator/VolumetricSource/setVolumetricSourceType** (optional) — `fVolumetricSourceType`
  - Description: Set Volumetric source type: 'mono' or 'hist'
  - Default: `val; }`

- **/generator/VolumetricSource/setVolumetricSourceSpectrumFilename** (optional) — `fVolumetricSourceSpectrumFilename`
  - Description: Input name of root file with spectrum TH1D or TH1F and energy in MeV
  - Default: `val; }`

- **/generator/VolumetricSource/setVolumetricSourceSpectrumHistName** (optional) — `fVolumetricSourceSpectrumHistName`
  - Description: Input name of TH1D or TH1F with energy in MeV!
  - Default: `val; }`

- **/generator/VolumetricSource/setVolumetricSourceMonoEnergy** (optional) — `fVolumetricSourceMonoEnergy`
  - Description: Set energy and unit of particles
  - Default: `val;}`
  - Units: `MeV`
  - Valid range: `fVolumetricSourceMonoEnergy >= 0.`

### /generator/diskSource/

- **/generator/diskSource/pdgCode** (optional) — `fDiskSourcePDGCode`
  - Description: Input PDG code of particle to throw
  - Default: `val; }`

- **/generator/diskSource/setDiskSourceType** (optional) — `fDiskSourceType`
  - Description: Set disk source type: 'mono' or 'hist'
  - Default: `val; }`

- **/generator/diskSource/setDiskSourceSpectrumFilename** (optional) — `fDiskSourceSpectrumFilename`
  - Description: Input name of root file with spectrum TH1D or TH1F and energy in MeV
  - Default: `val; }`

- **/generator/diskSource/setDiskSourceSpectrumHistName** (optional) — `fDiskSourceSpectrumHistName`
  - Description: Input name of TH1D or TH1F with energy in MeV!
  - Default: `val; }`

- **/generator/diskSource/setDiskSourceMonoEnergy** (optional) — `fDiskSourceMonoEnergy`
  - Description: Set energy and unit of particles
  - Default: `val;}`
  - Units: `MeV`
  - Valid range: `fDiskSourceMonoEnergy >= 0.`

- **/generator/diskSource/setDiskSourceRadius** (optional) — `fDiskSourceRadius`
  - Description: Set radius of disk
  - Default: `val;}`
  - Units: `cm`
  - Valid range: `fDiskSourceRadius >= 0.`

- **/generator/diskSource/setDiskSourcePositionCmd** (required) — ``
  - Description: Set position of center of disk
  - Default: `val;}`
  - Units: `cm`

- **/generator/diskSource/setDiskSourceAxis** (required) — ``
  - Description: Set axis of the disk.
  - Default: `val;}`

- **/generator/diskSource/setDiskSourceDirection** (required) — ``
  - Description: Set direction of particles emergying from the disk
  - Default: `val;}`

- **/generator/radioactiveParentSource/setRadioactiveParentSourceVolumeName** (optional) — `fRadioactiveParentSourceVolumeName`
  - Description: Set volume to inject particles into, must be defined in geometry file
  - Default: `val; }`

- **/generator/radioactiveParentSource/setRadioactiveParentSourceIsotope** (optional) — `fRadioactiveParentSourceIsotope`
  - Description: Input the atomic mass of the isotope appended to the chemical symbol
  - Default: `val; }`

- **/generator/radioactiveParentSource/setRadioactiveParentSourceAgeYrs** (optional) — `fRadioactiveParentSourceAgeYrs`
  - Description: Input age of the source in yrs
  - Default: `val; }`

