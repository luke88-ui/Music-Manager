## 2. Application Structure

Music Crate is organized around five primary destinations.

### Discover
The central discovery experience. Provides access to:
- Mood Discovery
- Album Roulette
- Genre Drift
- Forgotten Gems
- External album and artist exploration

### The Crate
The user's personal music collection.
Supports browsing, searching, organizing, and editing
albums, songs, artists, genres, and moods.

### Wishlist
A place to save albums and artists for future
investigation, listening, or acquisition.

### Listening Journal
A personal record of listening experiences,
including ratings, notes, moods, and observations.

### Settings
Application preferences, discovery configuration,
data management, and external integrations.

### Shared Album Identity
An album should retain a consistent identity across
Discover, Wishlist, The Crate, and Listening Journal.
Its discovery, ownership, and listening status should
be represented separately.






## 3. Discovery Experience

Discover is the central experience of Music Crate.
It provides multiple approaches to finding unfamiliar
music and revisiting existing discoveries.

### Mood Discovery
Allows users to explore albums based on emotional
characteristics and musical atmosphere.

### Album Roulette
Provides unexpected album selections using controlled
randomization and optional discovery preferences.

### Genre Drift
Explores relationships between genres, artists, and
musical scenes to introduce unfamiliar styles.

### Forgotten Gems
Surfaces previously encountered albums that have not
been revisited recently.

### External Exploration
Allows users to discover albums and artists outside
their existing personal collection.

### Discovery Principles
- Popularity is not the default measure of relevance.
- Recommendations should provide understandable
  explanations when possible.
- Users should control discovery preferences.
- Random discovery and targeted recommendations
  should remain distinct experiences.
- External discoveries can be saved to the Wishlist.
- Automated classifications should remain editable
  and distinguishable from user-defined information.







## 4. Music Data Model

### Album
Represents a conceptual album, independent of its
individual published editions.

Contains album-level information such as title,
artist associations, genres, and moods.

### Release
Represents a specific published edition of an album.

A conceptual album may have multiple releases.
Releases may differ in publication date, country,
format, artwork, tracklist, and external identifiers.

### Track
Represents a track's appearance and position on
a particular release.

### Recording
Represents the underlying recorded performance.
Multiple track appearances may refer to the same
recording.

### Other Entities
- Artist: Individual musicians or musical groups.
- Genre: Musical classifications.
- MoodTag: Subjective emotional or atmospheric tags.
- WishlistEntry: Saved discoveries.
- ListeningEntry: Personal listening experiences.

### Data Ownership
External metadata provides factual information and
suggestions. User-defined ratings, notes, preferences,
and personal classifications remain under user control.

### Implementation Scope
The initial implementation will distinguish Album
and Release. More advanced Recording and Track
relationships will be introduced when justified
by actual application requirements.






## 5. Application Architecture

Music Crate will use a layered architecture with
separation between presentation, application logic,
domain logic, and infrastructure.

### Presentation Layer
Built using Qt 6 Widgets.

Responsible for:
- Main window and navigation.
- User interaction and input.
- Displaying catalog and discovery information.
- Presenting operation results and errors.

The presentation layer should not directly manage
database operations or business rules.

### Application Layer
Coordinates application workflows.

Potential services:
- CatalogService
- DiscoveryService
- ListeningService
- WishlistService
- MetadataService

Responsible for coordinating domain operations
and repository interactions.

### Domain Layer
Contains the core music entities and business rules.

Responsible for:
- Album and release relationships.
- Artist associations.
- Genre and mood management.
- Catalog validation.
- Discovery logic.

The domain layer must remain independent of Qt
and SQLite.

### Infrastructure Layer
Provides technical implementations and integrations.

Responsible for:
- SQLite persistence.
- Repository implementations.
- External metadata providers.
- External listening and playback integrations.

### Architectural Principles
- Keep domain logic independent of infrastructure.
- Separate presentation from business logic.
- Use repositories to isolate persistence.
- Keep external integrations replaceable.
- Make core domain behavior independently testable.
