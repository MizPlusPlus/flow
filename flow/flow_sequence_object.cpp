#include "flow_sequence_object.h"
#include "flow_assert.h"
#include "flow_json.h"

#include "flow_leak_detector.h"

namespace flow
{
SequenceObject::SequenceObject()
  : Object(ObjectType::kSequence)
{
}

Object& SequenceObject::operator=(const Object& other)
{
  if (FLOWVERIFY(other.GetType() == ObjectType::kSequence))
    (*this) = static_cast<const SequenceObject&>(other);

  return (*this);
}

SequenceObject& SequenceObject::operator=(const SequenceObject& other)
{
  Object::operator=(other);
  duration_ = other.duration_;
  tracks_ = other.tracks_;
  bookmarks_ = other.bookmarks_;
  return (*this);
}

bool SequenceObject::operator==(const Object& other) const
{
  if (!FLOWVERIFY(other.GetType() == ObjectType::kSequence))
    return false;

  return ((*this) == static_cast<const SequenceObject&>(other));
}

bool SequenceObject::operator==(const SequenceObject& other) const
{
  return (Object::operator==(other) && duration_ == other.duration_ && tracks_ == other.tracks_ && bookmarks_ == other.bookmarks_);
}

void SequenceObject::WriteDuration(const Time& duration, Json& json)
{
  json.WriteTime(QLatin1String("duration"), duration);
}

void SequenceObject::WriteTracks(const ObjectKeyList& tracks, Json& json)
{
  json.WriteObjectKeyList(QLatin1String("tracks"), tracks);
}

void SequenceObject::WriteBookmarks(const BookmarkList& bookmarks, Json& json)
{
  QJsonArray json_array;
  for (BookmarkList::const_iterator i = bookmarks.begin(); i != bookmarks.end(); ++i)
  {
    const Time& t = i->first;
    const Bookmark& bookmark = i->second;

    Json json_bookmark;
    json_bookmark.WriteTime(QLatin1String("time"), t);
    bookmark.ToJson(json_bookmark);
    json_array << json_bookmark.objConst();
  }

  json.WriteValue(QLatin1String("bookmarks"), json_array);
}

void SequenceObject::ReadBookmarks(const Json& json, BookmarkList& bookmarks, Json* delta /*= nullptr*/)
{
  QJsonValue json_array_value;
  if (!json.ReadValue(QLatin1String("bookmarks"), json_array_value))
    return;

  BookmarkList new_bookmarks;
  QJsonArray json_array = json_array_value.toArray();
  for (int i = 0; i < json_array.size(); ++i)
  {
    Json json_bookmark(json_array[i].toObject());

    Time t;
    if (!json_bookmark.ReadTime(QLatin1String("time"), t))
      continue;

    Bookmark bookmark;
    bookmark.FromJson(json_bookmark);
    new_bookmarks[t] = bookmark;
  }

  if (bookmarks == new_bookmarks)
    return;

  if (delta)
    WriteBookmarks(bookmarks, *delta);

  bookmarks = new_bookmarks;
}

void SequenceObject::ToJson(Json& json) const
{
  Object::ToJson(json);
  WriteDuration(duration_, json);
  WriteTracks(tracks_, json);
  WriteBookmarks(bookmarks_, json);
}

void SequenceObject::FromJson(const Json& json, Json* delta /*= nullptr*/)
{
  Object::FromJson(json, delta);
  json.ReadTime(QLatin1String("duration"), duration_, delta);
  json.ReadObjectKeyList(QLatin1String("tracks"), tracks_, delta);
  ReadBookmarks(json, bookmarks_, delta);
}

bool SequenceObject::ShouldPause(const Time& old_playhead, Time& new_playhead) const
{
  for (BookmarkList::const_iterator i = bookmarks_.upper_bound(old_playhead); i != bookmarks_.end(); ++i)
  {
    if (i->first > new_playhead)
      break;  // did not reach this bookmark yet

    if (i->second.GetPause())
    {
      new_playhead = i->first;
      return true;
    }
  }

  return false;
}

Time SequenceObject::GetPrevTime(const Time& t) const
{
  if (bookmarks_.empty())
    return Time(0);

  BookmarkList::const_iterator i = bookmarks_.lower_bound(t);
  if (i == bookmarks_.begin())
    return Time(0);

  if (i == bookmarks_.end())
    return bookmarks_.rbegin()->first;

  return (--i)->first;
}

Time SequenceObject::GetNextTime(const Time& t) const
{
  BookmarkList::const_iterator i = bookmarks_.upper_bound(t);
  if (i != bookmarks_.end())
    return i->first;

  return duration_;
}

void SequenceObject::InsertBookmark(const Time& t, const Bookmark& bookmark, BookmarkList& bookmarks)
{
  bookmarks[t] = bookmark;
}

bool SequenceObject::MoveBookmark(const QUuid& id, const Time& t, BookmarkList& bookmarks)
{
  for (BookmarkList::iterator i = bookmarks.begin(); i != bookmarks.end(); ++i)
  {
    const Bookmark& bookmark = i->second;
    if (bookmark.GetId() != id)
      continue;

    if (i->first == t)
      break;  // no change, already at the specified time

    bookmarks[t] = bookmark;
    bookmarks.erase(i);
    return true;
  }

  return false;
}

bool SequenceObject::RemoveBookmark(const QUuid& id, BookmarkList& bookmarks)
{
  for (BookmarkList::iterator i = bookmarks.begin(); i != bookmarks.end(); ++i)
  {
    const Bookmark& bookmark = i->second;
    if (bookmark.GetId() != id)
      continue;

    bookmarks.erase(i);
    return true;
  }

  return false;
}
}  // namespace flow
