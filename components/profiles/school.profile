Profile: school
Description: Office, mail, maths and typing, for school and for work
# Useful at school and at a job, not a subject catalogue: a
# document, a spreadsheet, a talk, an inbox, a signed PDF, a graph.
# The browser and the PDF viewer are already on every desktop.
#
# GeoGebra has no Fedora or Debian package; Flathub carries the
# official one.
#
# Xournal++ from Flathub too (0.2.18, David, 26 Nov): on Fedora the
# package recommends texlive-latex-bin, and rpm-ostree layers what a
# package recommends -- 186 packages (all of texlive, ruby, ~40 perl)
# for one PDF annotator, measured in a container of the KDE image.
Requires: word-processor,
 spreadsheet,
 presentation,
 mail-client,
 pdf-annotator,
 typing-tutor,
 spell-check-english,
 geogebra,
 web-browser,
 document-viewer
Flatpak: geogebra=org.geogebra.GeoGebra,
 pdf-annotator=com.github.xournalpp.xournalpp
