/* The FreeType modules in a program with Empennage. FreeType includes this file in place of its own ftmodule.h, and the
 * linker then leaves out all other modules. docs/fonts.md names the files that an app can add: they need these modules.
 *
 * It has no include guard, because FreeType includes it more than one time. */

FT_USE_MODULE( FT_Module_Class, autofit_module_class )       /* the light hinting of all text */
FT_USE_MODULE( FT_Driver_ClassRec, tt_driver_class )         /* .ttf */
FT_USE_MODULE( FT_Driver_ClassRec, cff_driver_class )        /* .otf */
FT_USE_MODULE( FT_Module_Class, psaux_module_class )         /* cff needs it. */
FT_USE_MODULE( FT_Module_Class, psnames_module_class )       /* cff and sfnt need it. */
FT_USE_MODULE( FT_Module_Class, pshinter_module_class )      /* cff needs it. */
FT_USE_MODULE( FT_Module_Class, sfnt_module_class )          /* the tables of .ttf and .otf */
FT_USE_MODULE( FT_Renderer_Class, ft_smooth_renderer_class ) /* grayscale and subpixel images */
