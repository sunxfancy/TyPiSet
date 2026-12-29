@page 595 842 42 2 10

# {{title}}

## Abstract

A printed paper can place two columns side by side. A narrow reader needs a single column. We describe a small experiment that separates the author's decisions about structure from the reader's decisions about line breaks.

## 1. Input

The source contains a title, section headings and ordinary paragraphs. A build script fills in the title before the compiler reads the headings. The reader receives plain text and a page profile. It never evaluates the script.

## 2. Method

We compile the source once. The first rendering requests a page 595 points wide and 842 points tall. These dimensions select the profile recorded by the author. Each column shares the same type size and the space between columns stays fixed.

The second rendering requests a narrower page. Its dimensions do not match the profile. The renderer therefore selects a single column and computes the margin from the available space.

## 3. Reading order

Read down the first column before continuing at the top of the second column. The text has the same order on the narrow page. Line endings and page boundaries can move as the available width changes.

## 4. Reproduction

Compare the headings and final sentence in both outputs. Then repeat the print export with the same input and engine. The two print files should be identical, including the page coordinates of each line.

## 5. Limitations

This experiment uses a fixed-width font. A full publication workflow also needs shaping, embedded fonts, figure placement, mathematical notation and rules for keeping headings beside their paragraphs.

## Conclusion

The target selects the layout. The document retains the reading order.
