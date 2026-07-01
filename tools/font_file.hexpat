import std.io;
import std.math;
import type.fmt;

enum OffsetType : u8 {
    uint32 = 0,
    uint16 = 1,
};

enum GlyphEncoding : u8 {
    Bitmap = 0,
    RLE4 = 1,
};

bitfield FontMetaDataV3 {
  u8 version;
  u8 max_height;
  u16 number_of_glyphs;
  u16 wildcard_codepoint;
  u8 hash_table_size;
  u8 codepoint_bytes;
  u8 size;
  OffsetType offset_type : 1;
  GlyphEncoding glyph_encoding : 1;
};


struct HashTableEntry {
    u8 hash_value;
    u8 offset_table_size;
    u16 offset;
} [[format("format_hash_entry")]];

fn format_hash_entry(HashTableEntry entry) {
    return std::format("{} entries @ {}, 0x{:02X}", entry.offset_table_size, entry.offset,entry.hash_value );
};


FontMetaDataV3 header @ 0x00;
HashTableEntry hash_table[header.hash_table_size] @ header.size;

u32 offsetTableStart = addressof(hash_table) + sizeof(hash_table);

struct OffsetTableEntry {
    match (header.codepoint_bytes) {
        (2): u16 codepoint [[format("format_codepoint")]];
        (4): u32 codepoint [[format("format_codepoint")]];
    }
    match (header.offset_type) {
        (OffsetType::uint16): u16 offset;
        (OffsetType::uint32): u32 offset;
    }
} [[format("format_offset_table_entry")]];

fn format_codepoint(u16 codepoint) {
    return std::format("'{:c}'", codepoint);
};

fn format_offset_table_entry(OffsetTableEntry entry) {
    return std::format("'{:c}' @ 0x{:X}", entry.codepoint, entry.offset);
};

OffsetTableEntry offset_tables[header.number_of_glyphs] @ offsetTableStart;

u32 glyphTableStart = addressof(offset_tables) + sizeof(offset_tables);

bitfield bit {
    bool value : 1;
};

bitfield Row<auto W> {
    bit bits[W];
};

fn format_row(auto bits) {};

bitfield BitmapDataBits<auto W,auto H> {
    //u8 data[std::math::ceil(double(W*H)/8)];
    Row<W> row[H];
};

union BitmapData<auto W, auto H> {
BitmapDataBits<W,H> bits;


    u16 bitmap_bits = W * H [[export]];
    u8 bitmap_bytes = std::math::ceil(double(bitmap_bits) / 8);
    u8 bitmap_dwords = std::math::ceil(double(bitmap_bytes) / 4);
    u8 bytes[bitmap_dwords * 4];
};

struct GlyphData {
    char16 character = ' ' [[export]];
    
    u8 bitmap_width;
    u8 bitmap_height;
    s8 offset_left;
    s8 offset_top;
    
    u8 horizontal_advance;
    
    BitmapData<bitmap_width,bitmap_height> bitmap_data;    
} [[format("format_glyph")]];

fn format_glyph(GlyphData glyph) {
    return std::format("'{}' {}x{}", glyph.character, glyph.bitmap_height, glyph.bitmap_width);
};

GlyphData glyph_data[header.number_of_glyphs] @ glyphTableStart+4;

for (u32 i = 0, i < header.number_of_glyphs, i+=1) {
    u32 offset = addressof(glyph_data[i]) - glyphTableStart;
    for (u32 j = 0, j < header.number_of_glyphs, j+=1) {
        if (offset_tables[j].offset == offset) {
            glyph_data[i].character = char16(offset_tables[j].codepoint);
            break;
        }
    }
};

fn dump() {
for (i = 0, i < header.number_of_glyphs, i+=1) {
    std::print(" ");
    std::print("Glyph '{}'", glyph_data[i].character);
    std::print(" ");
    for (u32 row = 0, row < glyph_data[i].bitmap_height, row += 1) {
        str s = "";
        for (u32 col = 0, col < glyph_data[i].bitmap_width, col +=1) {
            if (glyph_data[i].bitmap_data.bits.row[row].bits[col].value) {
                s = s + "#";
            } else {
                s = s + "_";
            }
        }
        std::print("{}", s);
    }
}
};

dump();
