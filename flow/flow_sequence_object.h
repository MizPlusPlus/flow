#pragma once
#include "flow_object.h"
#include "flow_time.h"
#include "flow_object_key_list.h"
#include "flow_bookmark.h"

#include <optional>
#include <map>

namespace flow
{
class SequenceObject : public Object
{
public:
  typedef std::map<Time, Bookmark> BookmarkList;

  SequenceObject();
  Object& operator=(const Object& other) override;
  SequenceObject& operator=(const SequenceObject& other);
  bool operator==(const Object& obj) const override;
  bool operator==(const SequenceObject& obj) const;

  QColor DefaultColor() const override { return QColor(170, 94, 212); }
  const Time& GetDuration() const { return duration_; }
  void SetDuration(const Time& duration) { duration_ = duration; }
  static void WriteDuration(const Time& duration, Json& json);
  const ObjectKeyList& GetTracks() const { return tracks_; }
  void SetTracks(const ObjectKeyList& tracks) { tracks_ = tracks; }
  static void WriteTracks(const ObjectKeyList& tracks, Json& json);
  const BookmarkList& GetBookmarks() const { return bookmarks_; }
  void SetBookmarks(const BookmarkList& bookmarks) { bookmarks_ = bookmarks; }
  static void WriteBookmarks(const BookmarkList& bookmarks, Json& json);
  void ToJson(Json& json) const override;
  void FromJson(const Json& json, Json* delta = nullptr) override;

  // convenience
  bool ShouldPause(const Time& old_playhead, Time& new_playhead) const;
  Time GetPrevTime(const Time& t) const;
  Time GetNextTime(const Time& t) const;
  static void InsertBookmark(const Time& t, const Bookmark& bookmark, BookmarkList& bookmarks);
  static bool MoveBookmark(const QUuid& id, const Time& t, BookmarkList& bookmarks);
  static bool RemoveBookmark(const QUuid& id, BookmarkList& bookmarks);

private:
  Time duration_ = Time::ForSeconds(5);
  ObjectKeyList tracks_;
  BookmarkList bookmarks_;

  static void ReadBookmarks(const Json& json, BookmarkList& bookmarks, Json* delta = nullptr);
};

typedef std::unordered_set<const SequenceObject*> SeqPtrList;
}  // namespace flow
