#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace mexido {

/// A document, with what its own DTD says about entities and attributes applied to the text.
class source_text {
public:
    explicit source_text(std::string_view xml) : original_(xml) {}

    /// Replaces references to the entities that the DTD inside of a document defines, those between
    /// elements only if `also_content`. Unknown ones stay. Throws document_error for what would change
    /// the document, but is not supported. `xml` must outlive this.
    source_text(std::string_view xml, bool also_content);

    std::string_view expanded() const { return places_.empty() ? original_ : std::string_view(text_); }

    /// The line of the original document that a place in the expanded one comes from.
    std::size_t line_of(std::size_t at) const;

    struct place {
        std::size_t expanded = 0;
        std::size_t original = 0;
        bool is_replaced = false;  // all that follows comes from the same place, up to the next one
    };

private:
    std::string_view original_;
    std::string text_{};
    std::vector<place> places_{};  // in order; empty if nothing had to be replaced
};

}  // namespace mexido
