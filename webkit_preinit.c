// Linux workaround for webkit2gtk 2.46+ crash when godot_wry GDExtension loads.
//
// WHY THIS EXISTS:
//   webkit_website_data_manager_get_type() uses std::call_once internally.
//   GCC implements std::call_once by writing the callable into _ZSt15__once_callable
//   (a libstdc++ TLS variable), then calling pthread_once(flag, __once_proxy).
//   When webkit2gtk is loaded as a transitive dependency of a dlopen'd library
//   (which is what a GDExtension is), the R_X86_64_DTPMOD64 relocation for
//   _ZSt15__once_callable in webkit's GOT resolves to module 0 instead of
//   libstdc++'s module ID. webkit writes the callable to the wrong TLS slot;
//   __once_proxy reads the right slot, gets zero, calls zero -> SIGSEGV.
//
//   Pre-initializing the GType here forces that pthread_once to complete in
//   the main program context (before Godot's dlopen), where TLS resolves
//   correctly. Subsequent calls from the GDExtension find it already done.
//
// BUILD:
//   gcc -shared -fPIC -o webkit_preinit.so webkit_preinit.c \
//       $(pkg-config --cflags --libs webkit2gtk-4.1)
//
// USAGE:
//   LD_PRELOAD=/path/to/webkit_preinit.so godot --path /your/project
//
// Tested: Arch Linux, webkit2gtk-4.1 2.50.6, glib 2.86.4, Godot 4.6.1

#include <webkit2/webkit2.h>
#include <gtk/gtk.h>

__attribute__((constructor))
static void webkit_gtype_preinit(void) {
    if (!gtk_init_check(NULL, NULL)) return;
    g_type_class_ref(webkit_website_data_manager_get_type());
}
