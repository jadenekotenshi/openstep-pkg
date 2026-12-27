/*
 * All of ImageMagick's command line programs in one: which it is depends on the
 * name it is started by.  The programs in utilities/ are each a few lines that
 * call one of these functions, and linked statically every one of them would
 * be a whole copy of the library.  Public domain.
 */
#include "wand/studio.h"
#include "wand/MagickWand.h"

static const struct {
    const char *name;
    MagickCommand command;
} commands[] = {
    { "convert", ConvertImageCommand },
    { "compare", CompareImageCommand },
    { "composite", CompositeImageCommand },
    { "identify", IdentifyImageCommand },
    { "mogrify", MogrifyImageCommand },
    { "montage", MontageImageCommand },
    { "stream", StreamImageCommand },
    { NULL, NULL }
};

int
main(int argc, char **argv)
{
    ExceptionInfo *exception;
    ImageInfo *image_info;
    MagickBooleanType status;
    char *metadata = NULL;
    const char *name = strrchr(argv[0], '/');
    int i;

    name = name == NULL ? argv[0] : name + 1;
    for (i = 0; commands[i].name != NULL; i++)
        if (strcmp(name, commands[i].name) == 0)
            break;
    if (commands[i].name == NULL) {
        fprintf(stderr, "%s: start this as one of:", name);
        for (i = 0; commands[i].name != NULL; i++)
            fprintf(stderr, " %s", commands[i].name);
        fprintf(stderr, "\n");
        return 2;
    }
    MagickCoreGenesis(*argv, MagickTrue);
    MagickWandGenesis();
    exception = AcquireExceptionInfo();
    image_info = AcquireImageInfo();
    status = MagickCommandGenesis(image_info, commands[i].command, argc, argv,
        commands[i].command == IdentifyImageCommand ? &metadata : NULL, exception);
    if (metadata != NULL)
        metadata = DestroyString(metadata);
    image_info = DestroyImageInfo(image_info);
    exception = DestroyExceptionInfo(exception);
    MagickWandTerminus();
    return status != MagickFalse ? 0 : 1;
}
