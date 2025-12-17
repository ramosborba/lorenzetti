#include "G4Kernel/PrimaryGeneratorAction.h"
#include "G4Event.hh"
#include "G4ParticleGun.hh" // ADDED
#include "G4ParticleTable.hh" // ADDED
#include "G4ParticleDefinition.hh" // ADDED
#include "G4SystemOfUnits.hh" // ADDED

PrimaryGeneratorAction::PrimaryGeneratorAction( PrimaryGenerator *gen): 
  IMsgService("PrimaryGeneratorAction"),
  G4VUserPrimaryGeneratorAction()
{
  // We keep the original generator logic just to satisfy the constructor,
  // but we will create our own Gun for the dosimetry test.
  m_particleGun = new G4ParticleGun(1); // 1 particle per event
  
  // Define particle: Electron
  G4ParticleTable* particleTable = G4ParticleTable::GetParticleTable();
  G4ParticleDefinition* particle = particleTable->FindParticle("e-");
  m_particleGun->SetParticleDefinition(particle);
  
  // Define Energy: 6 MeV (Standard Linac energy)
  m_particleGun->SetParticleEnergy(6.0*MeV);
  
  // Define Position: -30 cm in Z (Outside the 40cm box, aiming at it)
  m_particleGun->SetParticlePosition(G4ThreeVector(0.0, 0.0, -30.0*cm));
  
  // Define Direction: Shooting towards +Z
  m_particleGun->SetParticleMomentumDirection(G4ThreeVector(0.0, 0.0, 1.0));
  
  MSG_INFO( "Hardcoded Dosimetry Gun Initialized: 6 MeV e- at Z=-30cm" );
}

PrimaryGeneratorAction::~PrimaryGeneratorAction()
{
  delete m_particleGun;
}

void PrimaryGeneratorAction::GeneratePrimaries(G4Event* anEvent)
{
  // Instead of calling m_generator (Pythia), we use our simple Gun
  m_particleGun->GeneratePrimaryVertex(anEvent);
}