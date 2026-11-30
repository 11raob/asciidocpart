add_library(asciidocpart MODULE
    asciidocpart.cpp
    asciidocpart.hpp
    asciidocpartfactory.cpp
    asciidocpartfactory.hpp
)

target_link_libraries(asciidocpart PRIVATE KF6::Parts Qt6::Widgets)

install(TARGETS asciidocpart DESTINATION ${KDE_INSTALL_PLUGINDIR}/kf6/parts)
