/* lightbleed.inc version 2.0-alpha.20260509
 * Persistence of Vision Raytracer scene description include file
 *
 * Light bleeding of colors in excess of rgb 1.
 *
 * Copyright © 2024, 2026 Richard Callwood III.  Some rights reserved.
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     https://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 * Vers.  Date         Comments
 * -----  ----         --------
 * 1.0    2024-Feb-02  Created.
 *        2026-Apr-21  Image type is inferred from filename extension.
 *        2026-Apr-26  "Filler" spikes are added.
 * 2.0    2026-May-09  Debugging...
 */
#ifndef (LightBleed_Inc_Temp) #declare LightBleed_Inc_Temp = version;
#version max (3.7, min (3.8, version));
#declare LIGHTBLEED_VERSION = 2.0;

//--------------------------------------------------------------

#declare LtBl__fn_Skim = function (x) { max (0, x - 1) }
#declare LtBl__fn_Cap = function (x) { min (1, x) }

//--------------------------------------------------------------

#macro LtBl__Image_map (s_File)
  #local ltbl_Type = strlwr (substr (s_File, strlen (s_File) - 3, 4))
  #switch (0)
    #case (strcmp (ltbl_Type, ".exr")) exr #break
    #case (strcmp (ltbl_Type, ".hdr")) hdr #break
    #else #error concat ("LightBleed: ", s_File, ": unsupported image format.")
  #end
  s_File
#end

//--------------------------------------------------------------

#macro LtBl__Check_positive (s_Param, Value)
  #if (Value <= 0)
    #error concat ("LightBleed: ", s_Param, " is ", str (Value, 0, 3), "; it must be positive.")
  #end
#end

//--------------------------------------------------------------

#macro LtBl__Check_counting (s_Param, Value)
  #if (Value <= 0)
    #error concat ("LightBleed: the number of ", s_Param, " is ", str (Value, 0, 3), "; it must be 1 or more.")
  #end
#end

//--------------------------------------------------------------
// Simpson's rule
#macro LtBl__Simpson (fn_Function, Start, Stop, nSteps)
  #local ltbl_Acc = 0;
  #local ltbl_Step = (Stop - Start) / nSteps;
  #local ltbl_Y0 = fn_Function (Start);
  #for (ltbl_I, 1, nSteps)
    #local ltbl_Y1 = fn_Function (Start + ltbl_Step * (ltbl_I - 0.5));
    #local ltbl_Y2 = fn_Function (Start + ltbl_Step * ltbl_I);
    #local ltbl_Acc = ltbl_Acc + (ltbl_Y0 + 4 * ltbl_Y1 + ltbl_Y2) * ltbl_Step / 6;
    #local ltbl_Y0 = ltbl_Y2;
  #end
  ltbl_Acc
#end

//--------------------------------------------------------------

#macro LtBl__Channel (Ch)
  #switch (Ch)
    #case (1) red #break
    #case (2) green #break
    #case (3) blue #break
  #end
#end

//==============================================================================

#declare LtBl_Canvas = box { 0, <image_width, image_height, 1> }

//--------------------------------------------------------------

#macro LtBl_Camera()
  camera
  { orthographic
    location <image_width, image_height, -20> / 2
    right image_width * x
    up image_height * y
  }
#end

//--------------------------------------------------------------

#macro LtBl_Pigment (s_Image, uv_Spikes, Rotation, RSpike, Power, Tightness)
  #local ltbl_Spikes = uv_Spikes + <0, 0>;
  LtBl__Check_counting ("spikes", ltbl_Spikes.x)
  LtBl__Check_counting ("levels", ltbl_Spikes.y)
  LtBl__Check_positive ("RSpike", RSpike)
  LtBl__Check_positive ("Power", Power)
  LtBl__Check_positive ("Tightness", Tightness)
  #local ltbl_2Spikes = floor (ltbl_Spikes.x);
  #if (mod (ltbl_2Spikes, 2) = 0) #local ltbl_2Spikes = ltbl_2Spikes / 2; #end

 //----- image functions -----
  #local LtBl_fn_Source0 = function
  { pigment
    { image_map { LtBl__Image_map (s_Image) once }
      scale <image_width, image_height, 1>
    }
  }
  #local LtBl_fn_lbSource = function
  { pigment
    { image_map { LtBl__Image_map (s_Image) interpolate 2 once }
      scale <image_width, image_height, 1>
    }
  }

 //----- the falloff function -----
  #local LTBL_RSPIKE = max (image_width, image_height) * RSpike;
  // LTBL_SPIKE_MIN ensures that the function tapers to zero at radius:
  #local LTBL_SPIKE_MIN = 1 / (1 + pow (Tightness, Power));
  #local LtBl_fn_Spike = function (x)
  { max (1 / (1 + pow (abs (x / LTBL_RSPIKE) * Tightness, Power)) - LTBL_SPIKE_MIN, 0)
  }

 //----- luminosity of level 1 spike -----
  #local LTBL_NOUTER = 4;
  #local LTBL_NINNER = ceil (sqrt (Tightness) * 2);
  #local LTBL_INNER = 3/20 * LTBL_RSPIKE;
  #local LTBL_OUTER = 1/2 * LTBL_RSPIKE;
  #local ltbl_L1Spike =
    LtBl__Simpson (LtBl_fn_Spike, 0, LTBL_INNER, LTBL_NINNER)
  + LtBl__Simpson (LtBl_fn_Spike, LTBL_INNER, LTBL_OUTER, LTBL_NOUTER)
  + LtBl__Simpson (LtBl_fn_Spike, LTBL_OUTER, LTBL_RSPIKE, LTBL_NOUTER);

 //----- add other spikes -----
  #local ltbl_Factor = 1;
  #for (ltbl_L, 2, ltbl_Spikes.y)
    #local ltbl_Factor = ltbl_Factor + pow (2, ltbl_L - 2) / ltbl_L;
  #end

 //----- Take reciprocal in order to maintain the original brightness:
  #local ltbl_LSpike = 1 / (ltbl_L1Spike * ltbl_Factor * ltbl_2Spikes * 2);

 //----- the final pigment -----
  pigment
  { average pigment_map
    { #for (ltbl_C, 1, 3)
        [ function
          { LtBl__fn_Cap
            ( ( #for (ltbl_L, 1, ltbl_Spikes.y)
                  #local ltbl_nRays = ceil (pow (2, ltbl_L - 2)) * ltbl_2Spikes;
                  #local ltbl_Start = Rotation + (ltbl_L = 1? 0: 90 / ltbl_nRays);
                  #for (ltbl_Angle, 1, ltbl_nRays)
                    #local ltbl_Unit = vrotate (x, (ltbl_Start + (ltbl_Angle / ltbl_nRays * 180)) * z);
                    #local ltbl_X = ltbl_Unit.x;
                    #local ltbl_Y = ltbl_Unit.y;
                    #for (ltbl_R, -floor (LTBL_RSPIKE / ltbl_L), floor (LTBL_RSPIKE / ltbl_L))
                      + LtBl__fn_Skim (LtBl_fn_lbSource (x - ltbl_X * ltbl_R, y - ltbl_Y * ltbl_R, 0).LtBl__Channel (ltbl_C))
                        * LtBl_fn_Spike (ltbl_R * ltbl_L)
                    #end
                  #end
                #end
              ) * ltbl_LSpike
              + LtBl__fn_Cap (LtBl_fn_Source0 (x, y, 0).LtBl__Channel (ltbl_C))
            )
          }
          color_map { [0 rgb 0] [1 LtBl__Channel (ltbl_C) 3] }
        ]
      #end
    }
  }
#end

//--------------------------------------------------------------

#macro LightBleed (s_Image, uv_Spikes, Rotation, RSpike, Power, Tightness)
  global_settings { assumed_gamma 1 }
  LtBl_Camera()
  object
  { LtBl_Canvas
    LtBl_Pigment (s_Image, uv_Spikes, Rotation, RSpike, Power, Tightness)
    finish { ambient 0 diffuse 0 emission 1 }
  }
#end

//--------------------------------------------------------------

#version LightBleed_Inc_Temp;
#end
