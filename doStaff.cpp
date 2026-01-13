#include <vector>
#include <memory>
#include <cstring>

const uint32_t initSize = 1024;

struct colorCount {
  uint32_t color;
  uint32_t count;
};

class DSU {
  std::vector<uint32_t> parent;

public:
  DSU() {
    parent.resize(initSize);
    for (std::size_t i = 0; i < initSize; ++i) {
      parent[i] = i;
    }
  }

  uint32_t find(uint32_t i) {
    if (parent[i] == i) {
      return i;
    }

    return parent[i] = find(parent[i]);
  }

  uint32_t get(uint32_t i) {
    return parent[i];
  }

  void write(uint32_t _parent, uint32_t child) {
    parent[child] = _parent;
  }

  void extend() {
    uint32_t currSize = parent.size();
    uint32_t newSize = currSize * 2;
    parent.resize(newSize);
    for (std::size_t i = currSize; i < newSize; ++i) {
      parent[i] = i;
    }
  }

  uint32_t size() {
    return parent.size();
  }
};

class smallVector {
  typedef std::vector<colorCount> Large;
  static constexpr int smallSize = 24;
  std::size_t size;
  union {
    Large large;
    colorCount small[smallSize];
  };

public:
  smallVector(): size(0) {}
  smallVector(smallVector&& other) noexcept : size(other.size) {
    if (size > smallSize) {
      new (&large) Large(std::move(other.large));
      other.large.~Large();
    } else {
      std::memcpy(small, other.small, sizeof(colorCount) * size);
    }
    other.size = 0;
  }

  ~smallVector() {
    if (size > smallSize) {
      large.~Large();
    }
  }

  colorCount& operator[](std::size_t i) {
    if (size > smallSize) {
      return large[i];
    } else {
      return small[i];
    }
  }

  const colorCount& operator[](std::size_t i) const {
    if (size > smallSize) {
      return large[i];
    } else {
      return small[i];
    }
  }

  void add(uint32_t color, uint32_t count = 1) {
    if (size < smallSize) {
      small[size].color = color;

      std::size_t i = 0;
      while (small[i].color != color) {
        i++;
      }

      if (i == size) {
        small[size].count = count;
        size++;
      } else {
        small[i].count += count;
      }
    } else if (size == smallSize) {
      for (std::size_t x = 0; x < size; ++x) {
        if (small[x].color == color) {
          small[x].count += count;
          return;
        }
      }
      makeLargeAndPush(colorCount{color, count});
    } else {
      for (std::size_t x = 0; x < large.size(); ++x) {
        if (large[x].color == color) {
          large[x].count += count;
          return;
        }
      }
      large.push_back(colorCount{color, count});
    }
  }

  uint32_t findBest() {
    uint32_t bestColor;
    uint32_t bestCount = 0;
    if (size > smallSize) {
      for (std::size_t i = 0; i < large.size(); ++i) {
        if (large[i].count > bestCount) {
          bestCount = large[i].count;
          bestColor = large[i].color;
        }
      }
    } else {
      for (std::size_t i = 0; i < size; ++i) {
        if (small[i].count > bestCount) {
          bestCount = small[i].count;
          bestColor = small[i].color;
        }
      }
    }

    return bestColor;
  }

  void mergeWith(const smallVector& other) {
    for (std::size_t i = 0; i < other.getSize(); ++i) {
      bool found = false;
      for (std::size_t j = 0; j < getSize(); ++j) {
        if (other[i].color == operator[](j).color) {
          operator[](j).count += other[i].count;
          found = true;
          break;
        }
      }

      if (!found) {
        pushBack(other[i]);
      }
    }
  }

  std::size_t getSize() const {
    return size > smallSize ? large.size() : size;
  }

  void pushBack(colorCount el) {
    if (size < smallSize) {
      small[size++] = el;
    } else if (size == smallSize) {
      makeLargeAndPush(el);
    } else {
      large.push_back(el);
    }
  }

private:
  void makeLargeAndPush(colorCount el) {
    colorCount tempSmall[smallSize];
    std::memcpy(tempSmall, small, sizeof(colorCount) * smallSize);

    new (&large) Large();
    large.reserve(smallSize * 2);

    large.insert(large.end(), tempSmall, tempSmall + smallSize);
    large.push_back(el);

    ++size;
  }
};

class groupStore {
  std::vector<uint32_t> store;

public:
  groupStore() {
    store.reserve(8);
  }

  void put(uint32_t group) {
    // reversed loop as it likely that the last group be the same
    const std::size_t size = store.size();

    if (size > 0) {
      const uint32_t* ptr = store.data();
      const uint32_t* curr = ptr + size;
      do {
        if (*(--curr) == group) {
          return;
        }
      } while (curr > ptr);
    }

    store.push_back(group);
  }

  uint32_t uniteIntoDSU(DSU& dsu) {
    if (store.empty()) {
      return 0;
    }

    auto base = dsu.find(store[0]);
    for (std::size_t i = 1; i < store.size(); ++i) {
      auto child = dsu.find(store[i]);
      if (base != child) {
        if (child < base) {
          dsu.write(child, base);
          base = child;
        } else {
          dsu.write(base, child);
        }
      }
    }

    return base;
  }

  void clear() {
    store.clear();
  }
};

constexpr uint8_t regionColor = 255;
// out must be memset 0
// not regionColor (0xff) in mask will be 0xff000000 in out
void doSomeStaff(
    const uint32_t* color,
    const uint8_t* mask,
    uint32_t* out,
    const std::size_t width,
    const std::size_t height
) {
  // alloc some space to not do small reseizes
  // if unlimited memory - could be reserved std::ceil((width * height) / 2.0) - max possible number of groups
  // if there is a chess board with pixels
  auto counts = std::vector<smallVector>();
  counts.resize(initSize);

  auto dsu = DSU();

  // first pass - mark partial groups (CCL) and count colors
  std::size_t lastGroup = 0;
  // first row
  for (std::size_t j = 0; j < width;) {
    while (j < width && mask[j] != regionColor) {
      j++;
    }
    if (j == width) {
      break;
    }
    ++lastGroup;
    if (lastGroup == counts.size()) {
      counts.resize(counts.size() * 2);
      dsu.extend();
    }
    auto& count = counts[lastGroup];
    do {
      std::size_t start = j;
      uint32_t currColor = color[j];
      do {
        out[j++] = lastGroup;
      } while (j < width && mask[j] == regionColor && color[j] == currColor);
      count.add(currColor, j - start);
    } while (j < width && mask[j] == regionColor);
  }

  // other rows
  auto upGroups = groupStore();
  for (std::size_t i = 1; i < height; ++i) {
    std::size_t rowLimit = (i + 1) * width;
    for (std::size_t j = i * width; j < rowLimit;) {
      // skip not region
      while (j < rowLimit && mask[j] != regionColor) {
        ++j;
      }
      if (j == rowLimit) {
        break;
      }

      // pass through the region and store groups to the up
      std::size_t startRegion = j;
      upGroups.clear();
      do {
        // store groups from the previous row
        if (mask[j - width] == regionColor) {
          uint32_t upGroup = out[j - width];
          upGroups.put(upGroup);
        }
        ++j;
      } while (j < rowLimit && mask[j] == regionColor);

      // unite groups and determine current group
      uint32_t currGroup = upGroups.uniteIntoDSU(dsu);
      if (currGroup == 0) {
        currGroup = ++lastGroup;
        if (lastGroup == counts.size()) {
          counts.resize(counts.size() * 2);
          dsu.extend();
        }
      }
      auto& count = counts[currGroup];

      // count colors and write the current group
      while (startRegion < j) {
        uint32_t currColor = color[startRegion];
        uint32_t startColor = startRegion;
        do {
          out[startRegion++] = currGroup;
        } while (startRegion < j && color[startRegion] == currColor);
        count.add(currColor, startRegion - startColor);
      }
    }
  }

  // combine groups
  std::unique_ptr<std::uint32_t []> groupColors(new std::uint32_t[lastGroup + 1]);
  groupColors[0] = 0xff000000; // full back with 0 transparent
  for (std::size_t i = 1; i < lastGroup + 1; ++i) {
    uint32_t parent = dsu.find(i);
    if (parent != i) {
      counts[parent].mergeWith(counts[i]);
    }
  }
  // count color for groups
  for (std::size_t i = 1; i < lastGroup + 1; ++i) {
    auto& count = counts[dsu.get(i)];
    uint32_t bestColor = count.findBest();
    groupColors[i] = bestColor;
  }

  // second pass - apply colors
  for (std::size_t i = 0; i < width * height; ++i) {
    out[i] = groupColors[out[i]];
  }
}
