/* lightbleed.inc version 1.0
 * Persistence of Vision Raytracer scene description include file
 *
 * Light bleeding of colors in excess of rgb 1.
 *
 * Copyright © 2024 Richard Callwood III.  All rights reserved.
 *
 * Vers.  Date         Comments
 * -----  ----         --------
 * 1.0    2024-Feb-02  Created.
 */
#ifndef (LightBleed_Inc_Temp) #declare LightBleed_Inc_Temp = version;
#version max (3.7, min (3.8, version));
#declare LIGHTBLEED_VERSION = 1.0;

#declare LTBL_EXR = 0;
#declare LTBL_HDR = 1;

#declare LtBl_Canvas = box { 0, <image_width, image_height, 1> }

#macro LtBl_Camera()
  camera
  { orthographic
    location <image_width, image_height, -20> / 2
    right image_width * x
    up image_height * y
  }
#end

#declare LtBl__fn_Skim = function (x) { max (0, x - 1) }
#declare LtBl__fn_Cap = function (x) { min (1, x) }

#macro LtBl_Pigment (s_Image, Type, nSpikes, Rotation, RSpike, Power, Tightness)
  #if (Tightness <= 0)
    #warning concat ("LtBl_Pigment(): Tightness is ", str (Tightness, 0, 3), "; it should be positive.")
  #end
 // the falloff function:
  #local ltbl_Rpixels = ceil (RSpike * max (image_width, image_height)); // spike length in pixels
  #local LTBL_FADEUP = pow (Tightness, Power);
  #local LTBL_FADEINV = 1 / (LTBL_FADEUP + 1);
  #local LTBL_FADENORM = (LTBL_FADEUP + 1) / LTBL_FADEUP;
  #local LtBl_fn_Falloff = function (x)
  { (1 / (1 + LTBL_FADEUP * pow (x / ltbl_Rpixels, Power)) - LTBL_FADEINV)
    * LTBL_FADENORM
  }
 // Add up the brightness of all the spike layers, then take the
 // reciprocal in order to maintain the original brightness.
  #local ltbl_Acc = 0;
  #for (ltbl_R, 1, ltbl_Rpixels - 1)
    #local ltbl_Acc = ltbl_Acc + LtBl_fn_Falloff (ltbl_R);
  #end
  #local ltbl_Dim = 1 / (1 + nSpikes * ltbl_Acc);
 // the pigment function, keeping the original anti-aliasing:
  #local LtBl_fn_Source = function
  { pigment
    { image_map
      { #switch (Type)
          #case (LTBL_EXR) exr #break
          #case (LTBL_HDR) hdr #break
          #else #error concat ("LtBl_Pigment: unknown image type ", str (Type, 0, 3), ".")
        #end
        s_Image once
      }
      scale <image_width, image_height, 1>
    }
  }
 // the pigment function, for the light bleeding:
  #local LtBl_fn_Source2 = function
  { pigment
    { image_map
      { #switch (Type)
          #case (LTBL_EXR) exr #break
          #case (LTBL_HDR) hdr #break
        #end
        s_Image interpolate 2 once
      }
      scale <image_width, image_height, 1>
    }
  }
 // the pigment:
  pigment
  { average pigment_map
    { [ function
        { LtBl__fn_Cap
          ( ( LtBl__fn_Skim (LtBl_fn_Source2 (x, y, 0).red)
              #for (ltbl_Angle, 1, nSpikes)
                #local ltbl_Unit = vrotate (x, (Rotation + (ltbl_Angle / nSpikes * 360)) * z);
                #local ltbl_X = ltbl_Unit.x;
                #local ltbl_Y = ltbl_Unit.y;
                #for (ltbl_R, 1, ltbl_Rpixels)
                  + LtBl__fn_Skim (LtBl_fn_Source2 (x - ltbl_X * ltbl_R, y - ltbl_Y * ltbl_R, 0).red)
                    * LtBl_fn_Falloff (ltbl_R)
                #end
              #end
            ) * ltbl_Dim
            + LtBl__fn_Cap (LtBl_fn_Source (x, y, 0).red)
          )
        }
        color_map { [0 rgb 0] [1 red 3] }
      ]
      [ function
        { LtBl__fn_Cap
          ( ( LtBl__fn_Skim (LtBl_fn_Source2 (x, y, 0).green)
              #for (ltbl_Angle, 1, nSpikes)
                #local ltbl_Unit = vrotate (x, (Rotation + (ltbl_Angle / nSpikes * 360)) * z);
                #local ltbl_X = ltbl_Unit.x;
                #local ltbl_Y = ltbl_Unit.y;
                #for (ltbl_R, 1, ltbl_Rpixels)
                  + LtBl__fn_Skim (LtBl_fn_Source2 (x - ltbl_X * ltbl_R, y - ltbl_Y * ltbl_R, 0).green)
                    * LtBl_fn_Falloff (ltbl_R)
                #end
              #end
            ) * ltbl_Dim
            + LtBl__fn_Cap (LtBl_fn_Source (x, y, 0).green)
          )
        }
        color_map { [0 rgb 0] [1 green 3] }
      ]
      [ function
        { LtBl__fn_Cap
          ( ( LtBl__fn_Skim (LtBl_fn_Source2 (x, y, 0).blue)
              #for (ltbl_Angle, 1, nSpikes)
                #local ltbl_Unit = vrotate (x, (Rotation + (ltbl_Angle / nSpikes * 360)) * z);
                #local ltbl_X = ltbl_Unit.x;
                #local ltbl_Y = ltbl_Unit.y;
                #for (ltbl_R, 1, ltbl_Rpixels)
                  + LtBl__fn_Skim (LtBl_fn_Source2 (x - ltbl_X * ltbl_R, y - ltbl_Y * ltbl_R, 0).blue)
                    * LtBl_fn_Falloff (ltbl_R)
                #end
              #end
            ) * ltbl_Dim
            + LtBl__fn_Cap (LtBl_fn_Source (x, y, 0).blue)
          )
        }
        color_map { [0 rgb 0] [1 blue 3] }
      ]
    }
  }
#end

#macro LightBleed (s_Image, Type, nSpikes, Rotation, RSpike, Power, Tightness)
  global_settings { assumed_gamma 1 }
  LtBl_Camera()
  object
  { LtBl_Canvas
    LtBl_Pigment (s_Image, Type, nSpikes, Rotation, RSpike, Power, Tightness)
    finish { ambient 0 diffuse 0 emission 1 }
  }
#end

#version LightBleed_Inc_Temp;
#end
