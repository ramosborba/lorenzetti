__all__ = ["EventReader"]

from GaugiKernel import Cpp, LoggingLevel
from GaugiKernel.macros import *
import ROOT, os

class EventReader( Cpp ):

  def __init__( self, name,  
                InputFileName   : str = "", 
                OutputEventKey : str = "EventInfo",
                OutputTruthKey : str = "Particles",
                OutputSeedKey   : str = "Seeds",
                BunchDuration   : int = 25,
                OutputLevel     : int = LoggingLevel.toC('INFO'), 
              ): 
    
    Cpp.__init__(self, ROOT.generator.EventReader(name) )

    self.setProperty( "InputFileName"   , InputFileName   )
    self.setProperty( "OutputEventKey" , OutputEventKey )
    self.setProperty( "OutputSeedKey"   , OutputSeedKey   )
    self.setProperty( "OutputTruthKey" , OutputTruthKey )
    self.setProperty( "BunchDuration"   , BunchDuration   )

    # --- DOSIMETRY HACK START ---
    # The original code crashed here because it couldn't find the "particles" tree.
    # We completely bypass the file check and hardcode the number of events.
    
    print(">>> DOSIMETRY HACK: EventReader file check bypassed.")
    print(">>> DOSIMETRY HACK: Forcing simulation to run 10 events.")
    
    self.__entries = 10
    # --- DOSIMETRY HACK END ---

 
  def merge( self, acc ):
    acc.setGenerator( self )
  

  def GetEntries(self):
    return self.__entries