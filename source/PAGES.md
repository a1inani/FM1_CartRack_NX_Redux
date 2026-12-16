# Page registration
In pages.h add a PageId before PAGE_COUNT and a designated entry in pages.
A tool needs a title, hint, rail and enter callback. Choose MAIN during testing
and TOOLS for release. Device demonstrates this with INSPECTOR_RAIL.
Use -DINSPECTOR_RAIL=MAIN when compiling to promote Device. Self-tests set
both placements explicitly. The tool shelf currently fits four comfortably.
For a modal tool add panel handling to panels() and workflowKey(). Return to
panel 0 on B after cleanup. Keep transport logic outside the renderer.
Full browsing pages supply paint and key callbacks. commands() supplies the
optional action row. Existing backup, filter and device dialogs retain their
own controls. Page changes are blocked during capture. Never start hardware
operations from paint or focus changes.
