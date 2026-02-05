1. Chosen Data Structure:
The _bids and _asks members of the OrderBook class are implemented using std::map<double, double, Compare>, where double represents price (key) and quantity (value), and Compare is std::greater<double> for bids (highest price first) and std::less<double> for asks (lowest price first).
2. Rationale for Choosing std::map:
Automatic Sorting by Price: The primary advantage of std::map is that it automatically keeps elements sorted by key (price). This is crucial for order book operations:
Best Bid/Offer (BBO) Access: The best bid (highest price) and best ask (lowest price) are always available at _bids.begin() and _asks.begin() respectively, providing O(1) access once the map is populated (or O(log N) if considering the implicit tree traversal to find the beginning, though often optimized).
Sorted Iteration: Functions like simulateMarketOrder (walking the book) and getLiquidity (summing quantities over N levels) require iterating through price levels in their natural sorted order. std::map provides efficient O(N) iteration for this.
Efficient Updates for Full Snapshots: The current implementation receives full L2 snapshots. The parseLevels method clears the existing map and rebuilds it. While each insertion into the map is O(log N), for a relatively small number of levels (e.g., 25-100 typical for L2 data), this results in an overall update time of roughly O(M log M) where M is the number of levels in the snapshot, which is highly performant as demonstrated by the low data processing latencies.
Unique Price Levels: std::map naturally handles unique price levels. If duplicate price levels were to arrive in the raw data (uncommon for L2 snapshots), the book_side[price] += quantity; logic correctly aggregates quantities at that price level.
3. Performance Characteristics of std::map (Big O Notation):
Insertion of one element: O(log N)
Deletion of one element: O(log N)
Finding an element (including begin()): O(log N)
Iteration over all M elements: O(M)
Clearing the map: O(N)
Where N is the number of elements currently in the map.
4. Alternative Data Structures Considered:
std::vector<PriceLevel> + std::sort:
Pros: Potentially faster raw insertion into the vector (O(1) amortized for push_back) followed by a single std::sort (O(M log M)). Could have better memory locality during iteration.
Cons: Accessing the best bid/ask would require the vector to be sorted first. Simulating market orders would still involve iterating through the sorted vector. The overall complexity for updates and common operations might not offer a significant advantage over std::map for the current data size and might add complexity to keep it sorted or find specific levels.
std::unordered_map<double, double>:
Pros: Average O(1) for insertions and lookups.
Cons: Does not maintain sorted order. This would make finding the BBO, iterating in price order for simulation, and calculating liquidity significantly more complex and less efficient (e.g., requiring extraction to a vector and sorting frequently). This makes it unsuitable for the core order book representation.
5. Suitability for Current Application:
Given the typical size of L2 order book snapshots (e.g., 25-100 price levels per side) and the full snapshot update mechanism:
The O(log N) factor for std::map operations remains very small.
The measured "Data Processing Latency" (which includes order book updates) is consistently very low (typically 65-110 µs), indicating that std::map is not a performance bottleneck for the current workload.
The ease of use and inherent sorted nature of std::map provide significant development and maintenance benefits, simplifying the logic for critical order book operations.
Conclusion: std::map provides an excellent balance of performance and ease of implementation for the OrderBook class within the current operational parameters and data scale of the Trade Simulator. Should the data volume per snapshot increase by orders of magnitude, or if incremental (delta) updates become the primary mechanism, a re-evaluation of data structures might be warranted, but for now, it is an appropriate and efficient choice.
